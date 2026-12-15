#!/usr/bin/env python3
"""Check arithmetic in the linked ARM player with a generated DOS fixture."""
import argparse
import importlib.util
from pathlib import Path
import subprocess


def fixture():
    yield ".intel_syntax noprefix\n.code16\n.global _start\n_start:\npush cs\npop ds"
    # Flag-dead SHLD with the upper half of EAX live. Include masked counts,
    # CL and the pinned core's existing results for undefined counts >16.
    for count in (*range(32), 32, 38, 48, 255):
        k = count & 31
        bits = (0x9463a72d << k) >> 16
        if k > 16:
            bits |= (0xa72d << (k-16)) >> 16
        for operand in (count, 'cl'):
            yield f"""mov eax,0xbeef9463
mov esi,0xcafea72d
mov ecx,{count}
shld ax,si,{operand}
add esi,edx
cmp eax,{0xbeef0000 | (bits & 65535)}
jne failed"""
    # A carry consumer blocks substitution. A zero count must preserve CF.
    yield """mov ax,0x8400
mov si,0x2000
clc
shld ax,si,1
jnc failed
stc
shld ax,si,32
jnc failed
cmp ax,0x0800
jne failed"""
    for n in (0, 17, -17, 0x7fffffff, -0x80000000, 0x80000001, -(1 << 34), 1 << 35):
        for d in (-2147483648, -37, -1, 1, 31, 2147483647):
            q = abs(n) // abs(d)
            if (n < 0) != (d < 0):
                q = -q
            if not -(1 << 31) <= q < (1 << 31):
                continue
            yield f"""mov eax,{n & 0xffffffff}
mov edx,{n >> 32}
mov ecx,{d}
idiv ecx
cmp eax,{q}
jne failed
cmp edx,{n - q*d}
jne failed"""
    # Verify #DE before either result register is written. All fault sites
    # encode "66 F7 F9" and the handler returns just past that instruction.
    yield """mov ax,0x3500
int 0x21
push es
push bx
mov dx,offset divide_error
mov ax,0x2500
int 0x21
xor di,di"""
    for index,(n,d) in enumerate(((12,0),(-2147483648,-1),(-(1<<63),-1),(1<<35,1)),1):
        yield f"""mov eax,{n & 0xffffffff}
mov edx,{n >> 32}
mov ecx,{d}
idiv ecx
cmp di,{index}
jne restore_failed
cmp eax,{n & 0xffffffff}
jne restore_failed
cmp edx,{n >> 32}
jne restore_failed"""
    yield """xor si,si
jmp restore
divide_error:
push bp
mov bp,sp
inc di
add word ptr ss:[bp+2],3
pop bp
iret
restore_failed:
mov si,1
restore:
pop dx
pop ds
mov ax,0x2500
int 0x21
push cs
pop ds
test si,si
jnz failed
mov dx,offset passed
mov ah,9
int 0x21
mov ax,0x4c00
int 0x21
failed:
mov ax,0x4c01
int 0x21
passed: .asciz "JIT math PASS$"
"""


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('build', type=Path)
    out = parser.parse_args().build.resolve()
    root = Path(__file__).resolve().parents[1]
    spec = importlib.util.spec_from_file_location('model', root/'tests/amiga/dosbox/check_pc_arm.py')
    model = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(model)
    model.OUT = out
    subprocess.run(['clang','--target=i386-none-elf','-c','-x','assembler','-','-o',out/'jitmath.o'],
                   input='\n'.join(fixture()), text=True, check=True)
    subprocess.run(['ld.lld','-m','elf_i386','--image-base=0','-Ttext','0x100','--oformat=binary',
                    out/'jitmath.o','-o',out/'JITMATH.COM'], check=True)
    for base in (0x12000040,0x150020c0):
        model.run(base, 'fixture', hardware={'cpu':1}, fixture=('JITMATH','JIT math PASS'))
