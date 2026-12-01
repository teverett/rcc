// EXPECT: 37
// STM8 arithmetic and logic executed on ucsim: ADD/ADC/SUB/SBC/CP/BCP/AND/OR/XOR across their
// addressing modes, ADDW/SUBW (#word, long, (off,sp)), ADDW SP/SUB SP, CPW X and Y, NEG/NEGW,
// INC/DEC/INCW/DECW on registers and memory, MUL X,A and Y,A, DIV X,A and Y,A, DIVW X,Y. Each
// check bumps `ok`; main returns the count.
char zp[256];
char v[4] = {100, 200, 15, 240};
int w = 1000;
int ok;
int main() {
#if defined(__STM8__)
    zp[0] = 0;
    if (v[0] != 100 || w != 1000) return 0;
    asm {
        ld a,#100
        add a,#50
        cp a,#150
        jrne F1
        inc g_ok+1
F1:     ld a,#200
        add a,g_v
        jrnc F2
        cp a,#44
        jrne F2
        inc g_ok+1
F2:     ld a,#1
        scf
        adc a,#1
        cp a,#3
        jrne F3
        inc g_ok+1
F3:     ldw x,#g_v
        ld a,#1
        add a,(x)
        add a,($02,x)
        cp a,#116
        jrne F4
        inc g_ok+1
F4:     ldw y,#1
        ld a,#10
        add a,(g_v,y)
        jrc F5
        cp a,#210
        jrne F5
        inc g_ok+1
F5:     ld a,#50
        sub a,#60
        jrnc F6
        cp a,#246
        jrne F6
        inc g_ok+1
F6:     ld a,#5
        scf
        sbc a,#2
        cp a,#2
        jrne F7
        inc g_ok+1
F7:     ld a,#$F0
        and a,#$3C
        cp a,#$30
        jrne F8
        inc g_ok+1
F8:     ld a,#$F0
        or a,g_v+2
        cp a,#$FF
        jrne F9
        inc g_ok+1
F9:     ld a,#$FF
        xor a,g_v+3
        cp a,#$0F
        jrne F10
        inc g_ok+1
F10:    ld a,#$80
        bcp a,#$7F
        jrne F11
        inc g_ok+1
F11:    ld a,#$5A
        push a
        ld a,#$0F
        and a,($01,sp)
        pop a
        cp a,#$5A
        jrne F12
        inc g_ok+1
F12:    ld a,#$0F
        push #$F0
        or a,($01,sp)
        xor a,($01,sp)
        pop $0080
        cp a,#$0F
        jrne F13
        inc g_ok+1
F13:    ld a,#7
        cp a,#9
        jrsge F14
        jrnc F14
        inc g_ok+1
F14:    ldw x,#1000
        addw x,#234
        cpw x,#1234
        jrne F15
        inc g_ok+1
F15:    ldw x,#10
        addw x,g_w
        subw x,#10
        cpw x,g_w
        jrne F16
        inc g_ok+1
F16:    ldw y,#5
        addw y,#$1000
        subw y,g_w
        cpw y,#$1005-1000
        jrne F17
        inc g_ok+1
F17:    ldw x,#300
        pushw x
        ldw x,#1
        addw x,($01,sp)
        ldw y,#2
        addw y,($01,sp)
        subw y,($01,sp)
        subw x,($01,sp)
        popw x
        cpw y,#2
        jrne F18
        inc g_ok+1
F18:    ldw x,sp
        sub sp,#10
        addw sp,#10
        pushw x
        ldw y,sp
        popw x
        addw y,#2
        ldw g_w,y
        cpw x,g_w
        jrne F19
        inc g_ok+1
F19:    ldw x,#$8000
        cpw x,#1
        jrsge F20
        inc g_ok+1
F20:    ldw y,#$8000
        cpw y,#1
        jrule F21
        inc g_ok+1
F21:    ld a,#5
        neg a
        cp a,#251
        jrne F22
        inc g_ok+1
F22:    mov $90,#3
        neg $90
        ld a,$90
        cp a,#253
        jrne F23
        inc g_ok+1
F23:    ldw x,#1
        negw x
        cpw x,#$FFFF
        jrne F24
        inc g_ok+1
F24:    ldw y,#$FFFF
        negw y
        decw y
        incw y
        incw y
        cpw y,#2
        jrne F25
        inc g_ok+1
F25:    mov $91,#9
        inc $91
        dec $91
        dec $91
        ld a,$91
        cp a,#8
        jrne F26
        inc g_ok+1
F26:    ldw x,#g_v
        inc (x)
        dec ($01,x)
        ld a,g_v
        add a,g_v+1
        cp a,#300-256
        jrne F27
        inc g_ok+1
F27:    ldw x,#200
        ld a,#3
        mul x,a
        cpw x,#600
        jrne F28
        inc g_ok+1
F28:    ldw y,#$FF
        ld a,#$FF
        mul y,a
        cpw y,#$FE01
        jrne F29
        inc g_ok+1
F29:    ldw x,#1000
        ld a,#7
        div x,a
        cp a,#6
        jrne F30
        cpw x,#142
        jrne F30
        inc g_ok+1
F30:    ldw y,#255
        ld a,#16
        div y,a
        cp a,#15
        jrne F31
        cpw y,#15
        jrne F31
        inc g_ok+1
F31:    ldw x,#60000
        ldw y,#7
        divw x,y
        cpw x,#8571
        jrne F32
        cpw y,#3
        jrne F32
        inc g_ok+1
F32:    ldw x,#100
        ldw y,#10
        div x,y
        cpw x,#10
        jrne F33
        inc g_ok+1
F33:    ld a,#$7F
        add a,#1
        jrnv F34
        jrpl F34
        inc g_ok+1
F34:    ld a,#$0F
        add a,#1
        jrnh F35
        inc g_ok+1
F35:    ld a,#$08
        add a,#$01
        jrh F36
        inc g_ok+1
F36:    ldw x,#1
        cpw x,#2
        jruge F37
        jreq F37
        inc g_ok+1
F37:    nop
    }
#endif
    return ok;
}
