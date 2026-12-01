// EXPECT: 1023
// 32-bit int/long wrap at their true width; unsigned compares, divides and shifts stay unsigned;
// signed division and remainder round toward zero; shifts and bitwise ops on negative values are
// two's complement; and an address held in a plain int indexes from the right base.
int arr[4] = {10, 20, 30, 40};

int main() {
    int ok = 0;
    int big = 0x7FFFFFFF;
    unsigned int u = 0xFFFFFFF0;
    long l = 0x7FFFFFFF;
    int neg = -7;
    int addr;
    int *p;
    big = big + 1;
    if (big == -2147483647 - 1) ok += 1;
    l = l + 1;
    if (l < 0) ok += 2;
    if (u > 16 && (int)u < 16) ok += 4;
    if (u / 16 == 0x0FFFFFFF && u % 7 == 0xFFFFFFF0 % 7) ok += 8;
    if (u >> 28 == 15 && neg >> 1 == -4) ok += 16;
    if (neg / 2 == -3 && neg % 2 == -1 && 7 / -2 == -3 && 7 % -2 == 1) ok += 32;
    if ((neg & 0xFF) == 0xF9 && (neg | 1) == -7 && (neg ^ -1) == 6 && ~neg == 6) ok += 64;
    if ((neg << 2) == -28) ok += 128;
    addr = (int)&arr[1];
    p = (int *)addr;
    if (p[1] == 30 && *(int *)(addr + 8) == 40) ok += 256;
    if (0x10000 * 0x10000 == 0) ok += 512;
    return ok;
}
