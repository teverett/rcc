// EXPECT: 3
// PHX/PHY/PLX/PLY, JMP (abs,X) through a jump table, BRA, and JMP (abs), run on py65's 65C02 core.
int r;

int stack_ops() {
    r = 0;
    asm {
        ldxi 5
        ldyi 9
        phx
        phy
        plx
        ply
        cpxi 9
        bne Lstk_fail
        cpyi 5
        bne Lstk_fail
        txa
        tay
        iny
        tya
        tax
        dex
        cpxi 9
        bne Lstk_fail
        ldai 1
        sta g_r
    Lstk_fail:
    }
    return r;
}

int jumps() {
    r = 0;
    asm {
        ldxi 2
        jmp (Ljt+x)
    Ljt:
        dblo Ljmp_fail
        dbhi Ljmp_fail
        dblo Ljmp_one
        dbhi Ljmp_one
    Lcell:
        dblo Ljmp_two
        dbhi Ljmp_two
    Ljmp_one:
        jmp (Lcell)
    Ljmp_two:
        bra Ljmp_ok
    Ljmp_fail:
        bra Ljmp_end
    Ljmp_ok:
        ldai 2
        sta g_r
    Ljmp_end:
    }
    return r;
}

int main() {
    return stack_ops() + jumps();
}
