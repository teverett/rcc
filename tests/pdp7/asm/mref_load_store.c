// PDP-7 lac, dac, dzm and their indirect forms, run on open-simh's pdp7. Cell 0203 points at 0202
// (law 0202 leaves 760202 there; an indirect reference uses its low 13 bits), cell 0204 at 0205.
// EXPECT_WORDS: 760005 040200 040201 140201 760202 040203 200200 060203 220203
// EXPECT_WORDS: 760205 040204 760007 040205 160204
// EXPECT_REG: AC 760005
// EXPECT_REG: 200 760005
// EXPECT_REG: 201 000000
// EXPECT_REG: 202 760005
// EXPECT_REG: 203 760202
// EXPECT_REG: 205 000000
int r;
int main() {
#if defined(__PDP7__)
    asm {
        law 5
        dac 0200
        dac 0201
        dzm 0201
        law 0202
        dac 0203
        lac 0200
        dac i 0203
        lac i 0203
        law 0205
        dac 0204
        law 7
        dac 0205
        dzm i 0204
        lac 0202
        dac G_r
    }
#endif
    return r;
}
