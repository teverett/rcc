// Control transfer from a C asm block: every Bcond, BR, BSR/RET, ACB loops, CASE, JUMP, JSR,
// CXP/CXPD/RXP, ENTER/EXIT and SAVE/RESTORE register lists (RESTORE/EXIT reverse the mask's bit
// order). None of it runs: an unconditional BR skips the block's body.
// EXPECT_BYTES: 82 89 08
// EXPECT_BYTES: 92 91
// EXPECT_BYTES: 62 89
// EXPECT_BYTES: 72 91
// EXPECT_BYTES: 7f 6a 04
// EXPECT_BYTES: 7c 0f
int main() {
#if defined(__NS32K__)
    asm {
        br skip
        beq skip
        bne skip
        bcs skip
        bcc skip
        bhi skip
        bls skip
        bgt skip
        ble skip
        bfs skip
        bfc skip
        blo skip
        bhs skip
        blt skip
        bge skip
        bsr skip
        acbd -3, r1, skip
        acbb 1, @0x100, skip
        caseb r1
        jump 4(r5)
        jsr 4(r5)
        cxp 2
        cxpd 4(r5)
        rxp 4
        ret 8
        enter [r0,r3,r7], 8
        exit [r0,r3,r7]
        save [r0,r3,r7]
        restore [r0,r3,r7]
    skip:
    }
#endif
    return 0;
}
