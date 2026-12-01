// RST n calls address 8*n, run on a real 8080 core: an INR A / RET handler is written at 0x0008
// and a bare RET at 0x0038, then RST 1 (twice) and RST 7 run. A starts at 40, so the result is 42.
// EXPECT: 42
unsigned char r;

int main() {
#if defined(__8080__)
    asm {
        mvi a, 0x3c
        sta 0x0008
        mvi a, 0xc9
        sta 0x0009
        sta 0x0038
        mvi a, 40
        rst 1
        rst 8
        rst 7
        sta g_r
    }
#endif
    return r;
}
