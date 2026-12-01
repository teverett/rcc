// EXPECT: 1
// A discarded `long` result (an expression statement) is popped off the hardware stack, so
// discarding one in a loop thousands of times doesn't overflow the stack into RAM.
long counter;
long next() { counter = counter + 1; return counter; }
int main() {
    int i;
    for (i = 0; i < 3000; i++) next();
    if (counter != 3000) return 0;
    return 1;
}
