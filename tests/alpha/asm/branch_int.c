// Alpha integer conditional branches, backward and forward.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/alpha.txt).
// EXPECT_WORDS: 0xE03FFFFF 0xE0200001 0x47FF041F 0xE43FFFFF 0xE4200001 0x47FF041F
// EXPECT_WORDS: 0xE83FFFFF 0xE8200001 0x47FF041F 0xEC3FFFFF 0xEC200001 0x47FF041F
// EXPECT_WORDS: 0xF03FFFFF 0xF0200001 0x47FF041F 0xF43FFFFF 0xF4200001 0x47FF041F
// EXPECT_WORDS: 0xF83FFFFF 0xF8200001 0x47FF041F 0xFC3FFFFF 0xFC200001 0x47FF041F
int main() {
#if defined(__alpha__)
    asm {
        branch_int_0: blbc t0,branch_int_0
        blbc t0,branch_int_1
        nop
        branch_int_1:
        branch_int_2: beq t0,branch_int_2
        beq t0,branch_int_3
        nop
        branch_int_3:
        branch_int_4: blt t0,branch_int_4
        blt t0,branch_int_5
        nop
        branch_int_5:
        branch_int_6: ble t0,branch_int_6
        ble t0,branch_int_7
        nop
        branch_int_7:
        branch_int_8: blbs t0,branch_int_8
        blbs t0,branch_int_9
        nop
        branch_int_9:
        branch_int_10: bne t0,branch_int_10
        bne t0,branch_int_11
        nop
        branch_int_11:
        branch_int_12: bge t0,branch_int_12
        bge t0,branch_int_13
        nop
        branch_int_13:
        branch_int_14: bgt t0,branch_int_14
        bgt t0,branch_int_15
        nop
        branch_int_15:
    }
#endif
    return 0;
}
