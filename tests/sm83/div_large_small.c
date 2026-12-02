// EXPECT: 1
// Division/modulo on this chip is repeated subtraction (no hardware divide) - a small divisor
// against a large dividend means a lot of loop iterations (see SM83Codegen.cpp's own
// emitDivMod() comment). This is a real-world case rather than a worst case, but it's the exact
// shape that first exposed a too-small frame budget in this project's own test harness
// (tests/run_tests.sh's check_sm83(); see also tests/unsigned_div_edges.c, run generically
// against every target including this one) - kept here as its own regression.
unsigned int a;
unsigned int one;
unsigned int b;

int main() {
    int result;
    result = 0;
    a = 0u - 6;
    one = 1;
    result = result + (a / one == a);
    result = result + (a % one == 0);
    b = 0u - 5;
    result = result + (a / b == 0);
    result = result + (a % b == a);
    return result == 4;
}
