// EXPECT: 7
// Globals after odd-sized ones are padded to their natural alignment: lwarx/stwcx. and lmw take an
// alignment exception on a misaligned word, so the reservation pair here only completes if `w`
// and `pair` are word-aligned.
char c = 1;
int w = 5;
char three[3] = {1, 2, 3};
short h = -2;
int pair[2] = {10, 20};
int r;

int main() {
#if defined(__POWERPC__)
    asm {
        li r3,0
        lis r4,g_w
        ori r4,r4,g_w
        andi. r5,r4,3
        bne ga_1
        li r6,0
        lwarx r7,r6,r4
        addi r7,r7,1
        stwcx. r7,r6,r4
        bne ga_1
        ori r3,r3,1
    ga_1:
        lis r4,g_pair
        ori r4,r4,g_pair
        mr r20,r31
        lmw r29,0(r4)
        add r8,r29,r30
        mr r31,r20
        cmpwi r8,30
        bne ga_2
        ori r3,r3,2
    ga_2:
        lis r4,g_h
        ori r4,r4,g_h
        andi. r5,r4,1
        bne ga_3
        ori r3,r3,4
    ga_3:
        lis r5,g_r
        ori r5,r5,g_r
        stw r3,0(r5)
    }
#endif
    if (w != 6 || c != 1 || three[2] != 3 || h != -2) return 0;
    return r;
}
