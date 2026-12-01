// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: displacement 40000 out of range -32768..32767
// rcc rejects this asm block: d16(An) displacements are signed 16-bit.
int main() {
#if defined(__68000__) && !defined(__MC68328__)
    asm {
        move.l 40000(a0),d0
    }
#endif
    return 0;
}
