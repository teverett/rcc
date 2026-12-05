// EXPECT: 42
//
// Same zero-page `@addr` fix as addr_placement_zeropage.c, but checking
// `&pinned` resolves to the literal requested zero-page address itself
// (the equate's whole point), not wherever the ordinary global-layout
// trailer would otherwise place it.
int pinned @64;

int main() {
    int addr;
    addr = &pinned;
    if (addr != 64) {
        return -1;
    }
    pinned = 42;
    return pinned;
}
