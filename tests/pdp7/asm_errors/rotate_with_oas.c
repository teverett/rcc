// The handbook's illegal example RAL OAS.
// EXPECT_ERROR: a rotate (ral, rar) can't combine with oas, cml or cma
// EXPECT_ERROR_LINE: 7
int main() {
#if defined(__PDP7__)
    asm {
        ral oas
    }
#endif
    return 0;
}
