// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: is an 80286 instruction, not available for this target
// TARGET: 8086
// 'leave' is an 80286 instruction; --target=8086 rejects it.
int main() {
#if defined(__8086__)
    asm {
        nop
        leave
    }
#endif
    return 0;
}
