// iot's raw field is bits 4-17.
// EXPECT_ERROR: 'iot' field 040000 is out of range
// EXPECT_ERROR_LINE: 7
int main() {
#if defined(__PDP7__)
    asm {
        iot 040000
    }
#endif
    return 0;
}
