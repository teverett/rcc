// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: 'rte' takes no operands, got 1
// rcc rejects this asm block: RTE has no operand.
int main() {
#ifdef __MC68328__
    asm {
        rte d0
    }
#endif
    return 0;
}
