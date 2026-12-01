// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: %asr5 is reserved; only %asr16-%asr31 are available
// rcc rejects this asm block: a reserved ancillary state register.
int x;
int main() {
#if defined(__SPARC__)
    asm {
        rd %asr5,%o0
    }
#endif
    return 0;
}
