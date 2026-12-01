// EXPECT_EXIT: 44
// EXPECT_STDOUT: done
// The OS keeps only the low byte of the status (300 & 255 == 44), and output printed before
// main returns is still flushed.
extern void moarvm_say(char *s);
int main() {
    moarvm_say("done");
    return 300;
}
