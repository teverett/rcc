// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: instruction of the KS10
// rcc rejects this asm block: WRAPR is the KS10's name; the KL10 writes APR with CONO APR,.
int main() {
#if defined(__PDP10__)
    asm {
        wrapr 0100
    }
#endif
    return 0;
}
