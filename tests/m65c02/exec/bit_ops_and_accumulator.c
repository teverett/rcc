// EXPECT: 15
// TSB/TRB, BIT #imm (Z only) and BIT abs,X (N and V from memory, so BVS/BVC/BMI are exercised),
// and INC A/DEC A, run on py65's 65C02 core. Each function returns its bit when every check passes.
unsigned char cell[2];
int r;

int test_and_set_reset() {
    r = 0;
    asm {
        ldai 0xF0
        sta g_cell
        ldai 0x0F
        tsb g_cell
        bne Ltsb_fail
        lda g_cell
        cmpi 0xFF
        bne Ltsb_fail
        ldai 0x81
        trb g_cell
        beq Ltsb_fail
        lda g_cell
        cmpi 0x7E
        bne Ltsb_fail
        ldai 1
        sta g_r
    Ltsb_fail:
    }
    return r;
}

int bit_modes() {
    r = 0;
    asm {
        ldai 0x7E
        biti 0x80
        bne Lbit_fail
        biti 0x02
        beq Lbit_fail
        ldai 0xC0
        sta g_cell+1
        ldxi 1
        ldai 0
        bit g_cell, x
        bvc Lbit_fail
        bpl Lbit_fail
        ldai 0x40
        sta g_cell+1
        bit g_cell, x
        bmi Lbit_fail
        bvs Lbit_ok
        bra Lbit_fail
    Lbit_ok:
        ldai 2
        sta g_r
    Lbit_fail:
    }
    return r;
}

int accumulator_inc_dec() {
    r = 0;
    asm {
        ldai 0x7F
        inc a
        bpl Lacc_fail
        dec
        dec a
        cmpi 0x7E
        bne Lacc_fail
        ldai 0xFF
        inc
        bne Lacc_fail
        ldai 4
        sta g_r
    Lacc_fail:
    }
    return r;
}

int sbc_decimal() {
    r = 0;
    asm {
        sed
        sec
        ldai 0x42
        sbci 0x13
        cld
        cmpi 0x29
        bne Ldec_fail
        ldai 8
        sta g_r
    Ldec_fail:
    }
    return r;
}

int main() {
    return test_and_set_reset() + bit_modes() + accumulator_inc_dec() + sbc_decimal();
}
