// EXPECT: 9
// Same bug as large_frame_sub.c, but with a frame size over 255 bytes - confirms the fix emits
// a real 32-bit immediate (opcode 81 /5 id) rather than just widening the truncated 8-bit one,
// which would still be wrong for a frame size that doesn't fit in a single byte at all.
int
f(void)
{
    unsigned char buf[300];
    buf[0] = 9;
    buf[299] = 3;
    return buf[0];
}

int main() { return f(); }
