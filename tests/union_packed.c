// EXPECT: 1
// '@packed' on a union (same syntax/placement as a struct's own, see
// grammar/c/CParser.g4's unionDecl) forces alignment to 1 - every member
// already starts at byte offset 0 regardless, so '@packed' only ever
// affects this union's own alignment, never a member's offset (see
// StructLayout.cpp's computeUnionLayout()).
union small @packed {
    char c;
    short s;
};

int main() {
    union small u;
    if (sizeof(u) < sizeof(short)) return 0;

    u.s = 0x0102;
    u.c = 7;
    if (u.c != 7) return 0;

    return 1;
}
