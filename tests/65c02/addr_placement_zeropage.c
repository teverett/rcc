// EXPECT: 7
//
// Same zero-page `@addr` fix as tests/6502/addr_placement_zeropage.c:
// placementLine()'s forward-padding `times` idiom can't place anything at
// an address behind wherever code generation has already reached, which a
// zero-page address always is by the time the global trailer runs.
// M65C02Codegen.cpp's global-emission loop now binds a zero-page `@addr`
// pin as a pure address equate instead.
int scratch @46;

int main() {
    scratch = 7;
    return scratch;
}
