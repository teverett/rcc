// Every call, branch and return the codegen emits is followed by an explicit nop in its delay
// slot: here the call to f pushes its argument (st %o0,[%o6]), and the argument cleanup
// (add %o6,4,%o6) comes only after the call's delay-slot nop, so it can't run before f reads
// the argument.
// The call word is fn_f's displacement: 30 words back (_start is 6 words, f 22, main's prologue
// and argument push 8).
// EXPECT_WORDS: 0xD023A000 0x7FFFFFE2 0x01000000 0x9C03A004
int f(int x) { return x; }
int main() {
    return f(3);
}
