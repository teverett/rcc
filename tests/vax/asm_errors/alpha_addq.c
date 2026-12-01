// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: unknown instruction 'addq'
// rcc rejects this asm block: ADDQ is an Alpha instruction, the VAX's successor.
int main() {
#if defined(__VAX__)
    asm {
        addq r1,r2,r3
    }
#endif
    return 0;
}
