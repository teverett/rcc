// EXPECT: 1
// Exercises this chip's own instruction forms the C codegen itself never emits, through an
// `asm { }` block: the high-RAM `ldh` forms and the `[hli]`/`[hld]` auto-increment/decrement
// loads and stores - see SM83Assembler.h's own header comment on what SM83 adds relative to the
// Z80. `g_src`/`g_buf`/`g_dst1`/`g_dst2` are real globals (`asm { }` can't address a C local -
// see SM83Codegen.h), named with rcc's own "g_" global-label prefix.
unsigned char src = 7;
unsigned char buf[2];
unsigned char dst1;
unsigned char dst2;

int main() {
    unsigned char hiRamByte;
    int ok;

    asm {
        ld a, [g_src]
        ld [0xFF80], a
        ldh a, [0x80]
        ld [g_dst1], a
    }
    hiRamByte = dst1;

    asm {
        ld hl, g_buf
        ld a, 11
        ld [hli], a
        ld a, 22
        ld [hli], a
    }

    asm {
        ld hl, g_buf+1
        ld a, [hld]
        ld [g_dst1], a
        ld a, [hl]
        ld [g_dst2], a
    }

    ok = 1;
    ok = ok && (hiRamByte == 7);
    ok = ok && (buf[0] == 11 && buf[1] == 22);
    ok = ok && (dst1 == 22);
    ok = ok && (dst2 == 11);
    return ok;
}
