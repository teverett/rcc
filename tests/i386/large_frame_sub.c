// EXPECT: 42
// Regression for I386Assembler's 'sub' immediate encoding: a local array big enough to push the
// function's own frame size past 127 bytes used to abort assembly entirely ("'sub': immediate
// operand must fit in a signed byte") because the prologue's `sub esp, <frameSize>` only ever
// emitted the 8-bit-immediate form of `sub` (opcode 83 /5 ib). 125 bytes of locals rounds the
// frame up to 128 bytes (4-byte aligned), just over that limit.
int
f(void)
{
    unsigned char buf[125];
    buf[0] = 42;
    buf[124] = 7;
    return buf[0];
}

int main() { return f(); }
