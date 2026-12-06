// EXPECT: 9
// Same regression as tests/i386/func_ptr_cast.c, but as a bare standalone cast expression (no
// local-initializer assignment in between) and on z80, the target the original bug report was
// confirmed against - z80 otherwise already supports function-pointer declarators and indirect
// calls with arguments, so this isolates the cast-to-function-pointer-type parse failure itself.
int triple(int x) {
    return x * 3;
}

int main() {
    return ((int (*)(int))(unsigned int)triple)(3);
}
