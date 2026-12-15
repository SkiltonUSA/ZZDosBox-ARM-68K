"""Stage optional ARMv7 dynrec arithmetic changes in an isolated build."""
import difflib


def prepare(out):
    directory = out / 'src/cpu/core_dynrec'
    patch = []

    def edit(name, replacements):
        path = directory / name
        original = text = path.read_text()
        for before, after in replacements:
            if text.count(before) != 1:
                raise ValueError(f'Unexpected pinned code in {name}: {before}')
            text = text.replace(before, after)
        path.write_text(text)
        relative = path.relative_to(out)
        patch.extend(difflib.unified_diff(original.splitlines(True), text.splitlines(True),
                                           fromfile=f'a/{relative}', tofile=f'b/{relative}'))

    # Keep the dividend and remainder in integer registers. The Cortex-A9
    # compiler uses __aeabi_idivmod for the narrow case instead of ldivmod.
    div = 'static bool DRC_CALL_CONV dynrec_idiv_dword(Bit32u op) {'
    edit('operators.h', [
        (div + '''
\tBits val=(Bit32s)op;
\tif (val==0) return CPU_PrepareException(0,0);''', div + '''
    const Bit32s val=(Bit32s)op;
    if (!val) return CPU_PrepareException(0,0);
    const Bit32s low=(Bit32s)reg_eax;
    if (reg_edx==(low<0 ? 0xffffffffu : 0u)) {
        if (low==(-2147483647-1) && val==-1) return CPU_PrepareException(0,0);
        reg_edx=low%val;
        reg_eax=low/val;
        return false;
    }
    // Avoid signed overflow in the original wide division as well.
    if (reg_edx==0x80000000u && !low && val==-1) return CPU_PrepareException(0,0);'''),
        ('dyn_dpshift_word_gencall(bool left)', 'dyn_dpshift_word_gencall(bool left, Bit8u count)'),
        ('proc_addr,t_DSHLw);', 'proc_addr,count && count<=16 ? t_LASTFLAG : t_DSHLw);'),
    ])

    # decode_fetchb remains the only immediate fetch. A variable shift (CL),
    # a zero count or an undefined wide count retains the existing helper.
    edit('decoder_opcodes.h', [
        ('if (immediate) gen_mov_byte_to_reg_low_imm(FC_OP3,decode_fetchb());',
         '''Bit8u count = 0;
    if (immediate) {
        count = decode_fetchb() & 31;
        gen_mov_byte_to_reg_low_imm(FC_OP3,count);
    }'''),
        ('else dyn_dpshift_word_gencall(left);', 'else dyn_dpshift_word_gencall(left,count);'),
    ])
    # The sentinel is a codegen-only tag. It is never stored in guest flags.
    edit('risc_armv4le-o3.h', [
        ('switch (flags_type) {', '''switch (flags_type) {
#if C_TARGETCPU == ARMV7LE
        case t_LASTFLAG: // SHLD r/m16,r16,imm with dead flags and count 1..16
            // r1 = (dest << 16) | src. r2 holds the masked count.
            cache_addd(BFI(HOST_a2, HOST_a1, 16, 16),pos);
            cache_addd(MOV_REG_LSL_REG(FC_RETOP, HOST_a2, HOST_a3),pos+4);
            cache_addd(MOV_REG_LSR_IMM(FC_RETOP, FC_RETOP, 16),pos+8);
            break;
#endif'''),
    ])
    (out / 'jit-math.patch').write_text(''.join(patch))
