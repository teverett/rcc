// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: '(d0)+': postincrement needs an address register
// rcc rejects this asm block: (Dn)+ isn't an addressing mode.
int main() {
#if defined(__68000__) && !defined(__MC68328__)
    asm {
        move.l (d0)+,d1
    }
#endif
    return 0;
}
