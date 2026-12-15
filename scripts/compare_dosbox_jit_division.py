#!/usr/bin/env python3
"""Count ARM instructions for a fixed corpus of valid guest signed divisions.

Invoke with the baseline and candidate Expanded build directories. This isolates
one linked helper, excluding generated calls and memory accesses in the caller.
The distribution is synthetic. Instruction counts do not predict cycle counts.
"""
import argparse
import importlib.util
from pathlib import Path
import random
import struct
import subprocess

from unicorn import Uc, UC_ARCH_ARM, UC_MODE_ARM, UC_HOOK_CODE
from unicorn.arm_const import (UC_CPU_ARM_CORTEX_A9, UC_ARM_REG_LR,
                              UC_ARM_REG_PC, UC_ARM_REG_R0, UC_ARM_REG_SP)

root = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('pack', root/'amiga/dosbox/elf.py')
pack = importlib.util.module_from_spec(spec)
spec.loader.exec_module(pack)


def counter(directory):
    path = directory/'dosbox.elf'
    base = 0x12000040  # Synthetic ARM model address.
    symbols = {}
    for line in subprocess.check_output(['/opt/homebrew/opt/llvm/bin/llvm-nm', path],
                                        text=True).splitlines():
        fields = line.split()
        if len(fields) == 3:
            symbols[fields[2]] = base + int(fields[0], 16)
    image, relocations, _ = pack.unpack(path.read_bytes(), expanded=True, jit_mib=4)
    for off in relocations:
        value, = struct.unpack_from('<I', image, off)
        struct.pack_into('<I', image, off, value + base)
    arm = Uc(UC_ARCH_ARM, UC_MODE_ARM)
    arm.ctl_set_cpu_model(UC_CPU_ARM_CORTEX_A9)
    arm.mem_map(base & ~4095, 0x4010000)
    arm.mem_write(base, bytes(image))
    regs = symbols['cpu_regs']
    count = 0

    def hook(cpu, pc, size, data):
        nonlocal count
        count += 1

    arm.hook_add(UC_HOOK_CODE, hook)

    def run(n, d):
        nonlocal count
        count = 0
        stop = base + 0x3100000
        arm.reg_write(UC_ARM_REG_SP, base + 0x3000000)
        arm.reg_write(UC_ARM_REG_LR, stop)
        arm.reg_write(UC_ARM_REG_R0, d & 0xffffffff)
        arm.mem_write(regs, struct.pack('<III', n & 0xffffffff, 0, (n >> 32) & 0xffffffff))
        arm.emu_start(symbols['_ZL17dynrec_idiv_dwordm'], stop, count=5000)
        assert arm.reg_read(UC_ARM_REG_PC) == stop and arm.reg_read(UC_ARM_REG_R0) == 0
        q, _, r = struct.unpack('<iii', arm.mem_read(regs, 12))
        assert q*d + r == n and abs(r) < abs(d) and n*r >= 0
        return count
    return run


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('baseline', type=Path)
    parser.add_argument('candidate', type=Path)
    args = parser.parse_args()
    baseline, candidate = counter(args.baseline), counter(args.candidate)
    rng = random.Random(19)
    for bits in (31, 35):
        results = []
        for _ in range(512):
            n = rng.randrange(-(1 << bits), 1 << bits)
            d = rng.randrange(128, 1 << 20) * rng.choice((-1, 1))
            results.append((baseline(n, d), candidate(n, d)))
        means = [sum(series)/len(series) for series in zip(*results)]
        print(f'Signed {bits+1}-bit sample, mean ARM instructions '
              f'baseline {means[0]:.2f}, candidate {means[1]:.2f}')
