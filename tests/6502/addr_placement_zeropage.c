// EXPECT: 7
//
// Regression test for the "`@addr` placement only works for high/trailing
// addresses, not zero-page scratch" bug: placementLine()'s forward-padding
// `times` idiom can't place anything at an address behind wherever code
// generation has already reached, which a zero-page address always is by
// the time the global trailer runs. M6502Codegen.cpp's global-emission loop
// now binds a zero-page `@addr` pin as a pure address equate instead (no
// bytes, no location-counter movement), the same mechanism already used for
// this backend's own pseudo-registers.
int scratch @48;

int main() {
    scratch = 7;
    return scratch;
}
