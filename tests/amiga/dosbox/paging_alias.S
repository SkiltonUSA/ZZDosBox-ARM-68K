/* Original protected-mode fixture: code alias remap and self-modifying code. */
#ifdef TEST_REGISTER_BLOCKS
#define OP_OFFSET 8
#else
#define OP_OFFSET 0
#endif
.intel_syntax noprefix
.code16
.global _start
_start:
 cli
 xor ax,ax
 mov ds,ax
 mov ss,ax
 mov sp,0x7000
 mov al,2
 out 0x92,al
 lgdt [gdt_ptr]
 lidt [idt_ptr]
 mov eax,cr0
 or al,1
 mov cr0,eax
 .byte 0xea
 .word pm,8
.code32
pm:
 mov ax,16
 mov ds,ax
 mov es,ax
 mov ss,ax
 mov esp,0x90000
 cld
 mov edi,0x10000
 xor eax,eax
 mov ecx,3072
 rep stosd
 mov dword ptr [0x10000],0x11003
#ifdef TEST_HIGH_BANK
 /* Alias the same page table into 16 MiB bank 16. */
 mov dword ptr [0x10100],0x11003
#endif
 mov edi,0x11000
 mov eax,3
 mov ecx,1024
pages:
 stosd
 add eax,4096
 loop pages
 mov eax,0x10000
 mov cr3,eax
 mov eax,cr0
 or eax,0x80000000
 mov cr0,eax
#ifdef TEST_X87
 /* Force the paged interpreter to exercise FXCH with a nonzero TOP,
  * a high-bank unaligned float and an operand straddling two pages. */
 fninit
 mov edi,0x10020003
 mov ebx,0x10020ffe
 mov dword ptr [edi],0x40600000
 mov dword ptr [ebx],-7
 fld dword ptr [edi]
 fldz
 fild dword ptr [ebx]
 fxch st(2)
 fxch st(0)
 fmul dword ptr [edi]
 fstp dword ptr [ebx]
 cmp dword ptr [0x20ffe],0x41440000
 jne fail
 fxch st(1)
 fistp dword ptr [edi]
 cmp dword ptr [0x20003],-7
 jne fail
 fistp dword ptr [ebx]
 cmp dword ptr [0x20ffe],0
 jne fail
 fnstsw ax
 test ax,0x3800
 jnz fail
#elif defined(TEST_GROUP_MATH)
 /* A register-only run followed by conditional exits tests lazy flags too. */
 mov esi,1024
math_loop:
 mov eax,0x80
 movsx ebx,al
 imul ebx,ebx,-2
 movzx ecx,al
 imul ebx,ecx
 shld ebx,eax,1
 test eax,0x80
 jz fail
 cmp ebx,65536
 jne fail
 dec esi
 jnz math_loop
#else
 /* Exercise a virtual code alias, CR3 remapping and physical-alias SMC. */
#ifdef TEST_REGISTER_BLOCKS
 mov eax,0x90909090
 mov [0x190000],eax
 mov [0x190004],eax
 mov [0x191000],eax
 mov [0x191004],eax
#endif
 mov byte ptr [0x190000+OP_OFFSET],0xb8
 mov dword ptr [0x190001+OP_OFFSET],0x11111111
 mov byte ptr [0x190005+OP_OFFSET],0xc3
 mov byte ptr [0x191000+OP_OFFSET],0xb8
 mov dword ptr [0x191001+OP_OFFSET],0x22222222
 mov byte ptr [0x191005+OP_OFFSET],0xc3
 mov dword ptr [0x11604],0x190003
 mov ecx,cr3
 mov cr3,ecx
#ifdef TEST_HIGH_BANK
 mov edi,0x10181000
#else
 mov edi,0x181000
#endif
 /* Repeat beyond the interpreter burst so this alias also reaches JIT. */
 mov esi,64
alias_0:
 call edi
 cmp eax,0x11111111
 jne fail
 dec esi
 jnz alias_0
 mov dword ptr [0x11604],0x191003
 mov ecx,cr3
 mov cr3,ecx
 /* Repeat beyond the interpreter burst so this alias also reaches JIT. */
 mov esi,64
alias_1:
 call edi
 cmp eax,0x22222222
 jne fail
 dec esi
 jnz alias_1
 mov dword ptr [0x191001+OP_OFFSET],0x33333333
 /* Repeat beyond the interpreter burst so this alias also reaches JIT. */
 mov esi,64
alias_2:
 call edi
 cmp eax,0x33333333
 jne fail
 dec esi
 jnz alias_2
#endif
 /* Leave the BIOS text aperture unmapped at stop, like a paged OS may.
  * Teardown must not invoke a guest fault after its escape frame unwinds. */
 mov dword ptr [0x112e0],0
 mov eax,cr3
 mov cr3,eax
 mov word ptr [0x500],0xfa17
 jmp idle
fail:
 mov word ptr [0x500],0xfa11
idle:
 hlt
 jmp idle
#if defined(TEST_REGISTER_BLOCKS) || defined(TEST_HIGH_BANK) || defined(TEST_GROUP_MATH)
pf:
 jmp fail
#else
pf:
 push eax
 mov eax,cr2
 cmp eax,0x180000
 jne fail
 mov dword ptr [0x11600],0x180003
 mov eax,cr3
 mov cr3,eax
 inc dword ptr [0x504]
 pop eax
 add esp,4
 iretd
#endif
.balign 8
gdt:
 .quad 0
 .quad 0x00cf9a000000ffff
 .quad 0x00cf92000000ffff
gdt_end:
gdt_ptr:
 .word gdt_end-gdt-1
 .long gdt
idt:
 .space 14*8
 .word pf,8
 .byte 0,0x8e
 .word 0
idt_end:
idt_ptr:
 .word idt_end-idt-1
 .long idt
.org 510
.word 0xaa55
