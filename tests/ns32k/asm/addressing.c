// Every general addressing mode from a C asm block: register, register relative, memory
// relative off fp/sp/sb, immediate, absolute, external, top of stack, memory space off
// fp/sp/sb, program memory (a label, *+disp and disp(pc)), and scaled index on several bases,
// with displacements of each size.
// EXPECT_BYTES: 17 48 3f
// EXPECT_BYTES: 17 48 80 40
// EXPECT_BYTES: 17 48 c0 00 20 00
// EXPECT_BYTES: 97 ef 4a 5c 04 08
// EXPECT_BYTES: 97 b5 01 02 03 00
int tab[4];
int main() {
#if defined(__NS32K__)
    asm {
        movd 63(r1), r0
        movd 64(r1), r0
        movd 8192(r1), r0
        movd 4(r1)[r2:w], 8(r3)[r4:d]
        movd ext(1)+2, ext(3)
        movd 8(-4(fp)), r1
        movd 3(12(sp)), r1
        movd 0(16(sb)), r1
        movd @g_tab+4, r1
        movd tos, r1
        movd r1, tos
        movd -8(fp), r1
        movd 12(sp), r1
        movd 20(sb), r1
    here:
        movd here, r1
        movd *+10, r1
        movd 16(pc), r1
        movd @g_tab[r2:d], r1
        movd r3[r4:b], r1
        movd tos[r1:q], r2
        addr @g_tab, r0
        addr 8(r0)[r1:d], r2
    }
#endif
    return 0;
}
