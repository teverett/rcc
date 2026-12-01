// Every FBfcc condition, forward, backward and annulled.
// Assembled through an asm block; the linked image must contain these big-endian
// instruction words in order (expected values from tests/isa/sparc.txt).
// EXPECT_WORDS: 0x11800002 0x01000000 0x01000000 0x11bfffff 0x01000000 0x31800002
// EXPECT_WORDS: 0x01000000 0x01800002 0x01000000 0x01000000 0x01bfffff 0x01000000
// EXPECT_WORDS: 0x21800002 0x01000000 0x0f800002 0x01000000 0x01000000 0x0fbfffff
// EXPECT_WORDS: 0x01000000 0x2f800002 0x01000000 0x0d800002 0x01000000 0x01000000
// EXPECT_WORDS: 0x0dbfffff 0x01000000 0x2d800002 0x01000000 0x0b800002 0x01000000
// EXPECT_WORDS: 0x01000000 0x0bbfffff 0x01000000 0x2b800002 0x01000000 0x09800002
// EXPECT_WORDS: 0x01000000 0x01000000 0x09bfffff 0x01000000 0x29800002 0x01000000
// EXPECT_WORDS: 0x07800002 0x01000000 0x01000000 0x07bfffff 0x01000000 0x27800002
// EXPECT_WORDS: 0x01000000 0x05800002 0x01000000 0x01000000 0x05bfffff 0x01000000
// EXPECT_WORDS: 0x25800002 0x01000000 0x03800002 0x01000000 0x01000000 0x03bfffff
// EXPECT_WORDS: 0x01000000 0x23800002 0x01000000 0x03800002 0x01000000 0x01000000
// EXPECT_WORDS: 0x03bfffff 0x01000000 0x23800002 0x01000000 0x13800002 0x01000000
// EXPECT_WORDS: 0x01000000 0x13bfffff 0x01000000 0x33800002 0x01000000 0x13800002
// EXPECT_WORDS: 0x01000000 0x01000000 0x13bfffff 0x01000000 0x33800002 0x01000000
// EXPECT_WORDS: 0x15800002 0x01000000 0x01000000 0x15bfffff 0x01000000 0x35800002
// EXPECT_WORDS: 0x01000000 0x17800002 0x01000000 0x01000000 0x17bfffff 0x01000000
// EXPECT_WORDS: 0x37800002 0x01000000 0x19800002 0x01000000 0x01000000 0x19bfffff
// EXPECT_WORDS: 0x01000000 0x39800002 0x01000000 0x1b800002 0x01000000 0x01000000
// EXPECT_WORDS: 0x1bbfffff 0x01000000 0x3b800002 0x01000000 0x1d800002 0x01000000
// EXPECT_WORDS: 0x01000000 0x1dbfffff 0x01000000 0x3d800002 0x01000000 0x1f800002
// EXPECT_WORDS: 0x01000000 0x01000000 0x1fbfffff 0x01000000 0x3f800002 0x01000000
int main() {
#if defined(__SPARC__)
    asm {
        fba fbf_1
        nop
    fbf_1:
    fbf_2:
        nop
        fba fbf_2
        nop
        fba,a fbf_3
        nop
    fbf_3:
        fbn fbf_4
        nop
    fbf_4:
    fbf_5:
        nop
        fbn fbf_5
        nop
        fbn,a fbf_6
        nop
    fbf_6:
        fbu fbf_7
        nop
    fbf_7:
    fbf_8:
        nop
        fbu fbf_8
        nop
        fbu,a fbf_9
        nop
    fbf_9:
        fbg fbf_10
        nop
    fbf_10:
    fbf_11:
        nop
        fbg fbf_11
        nop
        fbg,a fbf_12
        nop
    fbf_12:
        fbug fbf_13
        nop
    fbf_13:
    fbf_14:
        nop
        fbug fbf_14
        nop
        fbug,a fbf_15
        nop
    fbf_15:
        fbl fbf_16
        nop
    fbf_16:
    fbf_17:
        nop
        fbl fbf_17
        nop
        fbl,a fbf_18
        nop
    fbf_18:
        fbul fbf_19
        nop
    fbf_19:
    fbf_20:
        nop
        fbul fbf_20
        nop
        fbul,a fbf_21
        nop
    fbf_21:
        fblg fbf_22
        nop
    fbf_22:
    fbf_23:
        nop
        fblg fbf_23
        nop
        fblg,a fbf_24
        nop
    fbf_24:
        fbne fbf_25
        nop
    fbf_25:
    fbf_26:
        nop
        fbne fbf_26
        nop
        fbne,a fbf_27
        nop
    fbf_27:
        fbnz fbf_28
        nop
    fbf_28:
    fbf_29:
        nop
        fbnz fbf_29
        nop
        fbnz,a fbf_30
        nop
    fbf_30:
        fbe fbf_31
        nop
    fbf_31:
    fbf_32:
        nop
        fbe fbf_32
        nop
        fbe,a fbf_33
        nop
    fbf_33:
        fbz fbf_34
        nop
    fbf_34:
    fbf_35:
        nop
        fbz fbf_35
        nop
        fbz,a fbf_36
        nop
    fbf_36:
        fbue fbf_37
        nop
    fbf_37:
    fbf_38:
        nop
        fbue fbf_38
        nop
        fbue,a fbf_39
        nop
    fbf_39:
        fbge fbf_40
        nop
    fbf_40:
    fbf_41:
        nop
        fbge fbf_41
        nop
        fbge,a fbf_42
        nop
    fbf_42:
        fbuge fbf_43
        nop
    fbf_43:
    fbf_44:
        nop
        fbuge fbf_44
        nop
        fbuge,a fbf_45
        nop
    fbf_45:
        fble fbf_46
        nop
    fbf_46:
    fbf_47:
        nop
        fble fbf_47
        nop
        fble,a fbf_48
        nop
    fbf_48:
        fbule fbf_49
        nop
    fbf_49:
    fbf_50:
        nop
        fbule fbf_50
        nop
        fbule,a fbf_51
        nop
    fbf_51:
        fbo fbf_52
        nop
    fbf_52:
    fbf_53:
        nop
        fbo fbf_53
        nop
        fbo,a fbf_54
        nop
    fbf_54:
    }
#endif
    return 0;
}
