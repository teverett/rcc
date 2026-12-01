// EXPECT: -6902
// An asm block reads its own flash with lpm: Z points at an `ldi r16, 0x5A` instruction word
// (0xE50A) that an rjmp skips over, `lpm rd, ai (r30)` reads its low byte and `lpm rd, (r30)`
// its high byte, and implied `lpm` reads the high byte again into r0.
int r;
int h;

int main() {
    asm {
        rjmp pm_code
        pm_table: ldi r16, 0x5A
        pm_code: ldiwc r30, pm_table
        lpm r20, ai (r30)
        lpm r21, (r30)
        lpm
        sts g_r, r20
        sts g_r+1, r21
        sts g_h, r0
        sts g_h+1, r23
    }
    if (h != 0xE5) return 1;
    return r;
}
