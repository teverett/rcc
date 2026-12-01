// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: 'and' can't use an address register ('a3') as its source
// rcc rejects this asm block: AND has no address-register form.
int main() {
#ifdef __MC68328__
    asm {
        and.w a3,d0
    }
#endif
    return 0;
}
