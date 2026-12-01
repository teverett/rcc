// EXPECT: 1
// TARGET: i286
// The real-mode-usable part of the 80286's system group: SMSW (protection-enable is clear in
// real mode), LMSW writing that value back, CLTS, and SIDT/SGDT reading back what LIDT/LGDT
// loaded (the originals are saved first and restored after). LLDT/SLDT/LTR/STR/LAR/LSL/VERR/VERW/ARPL raise invalid-opcode in real mode, so they
// are covered by encoding tests only.
int r[4];
int idt[3];
int gdt[3];
int newgdt[3] = {0x0027, 0x5000, 0x0000};
int back[3];
int newidt[3] = {0x03ff, 0x0000, 0x0000};

int main() {
#if defined(__80286__)
    asm {
        smsw ax
        and ax, 1
        mov [g_r], ax
        smsw ax
        lmsw ax
        clts
        sidt [g_idt]
        sgdt [g_gdt]
        lgdt [g_newgdt]
        sgdt [g_back]
        lgdt [g_gdt]
        lidt [g_newidt]
        sidt [g_r+2]
        lidt [g_idt]
    }
#endif
    if (r[0] != 0) return 10;
    if (back[0] != 0x27 || back[1] != 0x5000) return 12;
    if (r[1] != 0x3ff || r[2] != 0) return 13;
    return 1;
}
