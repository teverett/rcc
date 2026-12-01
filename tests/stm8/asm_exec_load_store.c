// EXPECT: 40
// STM8 loads, stores and moves executed on ucsim: LD/LDW in every addressing mode (short and
// long direct, (x)/(y), short/long offset, (off,sp), [ptr.w], ([ptr.w],x), ([ptr.w],y)), the
// register-pair forms, MOV, CLR/CLRW, EXG/EXGW, PUSH/POP and PUSHW/POPW. Each check bumps `ok`
// when the loaded value is right; main returns the count. `zp` covers RAM $80-$FF so the short
// (8-bit) address forms have scratch bytes to use.
char zp[256];
char buf[8] = {11, 22, 33, 44, 55, 66, 77, 88};
int words[2] = {0x1234, 0x5678};
int ptr;
char ok;
char out[4];
int main() {
#if defined(__STM8__)
    zp[0] = 0;
    ptr = 0;
    out[0] = 0;
    if (buf[7] != 88 || words[1] != 0x5678) return 0;
    asm {
        ld a,#$5A
        ld $80,a
        clr a
        ld a,$80
        cp a,#$5A
        jrne F1
        inc g_ok
F1:     ld a,g_buf+2
        cp a,#33
        jrne F2
        inc g_ok
F2:     ldw x,#g_buf
        ld a,(x)
        cp a,#11
        jrne F3
        inc g_ok
F3:     ld a,($03,x)
        cp a,#44
        jrne F4
        inc g_ok
F4:     ldw x,#5
        ld a,(g_buf,x)
        cp a,#66
        jrne F5
        inc g_ok
F5:     ldw y,#g_buf
        ld a,(y)
        cp a,#11
        jrne F6
        inc g_ok
F6:     ld a,($06,y)
        cp a,#77
        jrne F7
        inc g_ok
F7:     ldw y,#7
        ld a,(g_buf,y)
        cp a,#88
        jrne F8
        inc g_ok
F8:     ldw x,#g_buf
        ldw $82,x
        ld a,[$82.w]
        cp a,#11
        jrne F9
        inc g_ok
F9:     ldw g_ptr,x
        ld a,[g_ptr.w]
        cp a,#11
        jrne F10
        inc g_ok
F10:    ldw x,#4
        ld a,([$82.w],x)
        cp a,#55
        jrne F11
        inc g_ok
F11:    ldw x,#1
        ld a,([g_ptr.w],x)
        cp a,#22
        jrne F12
        inc g_ok
F12:    ldw y,#2
        ld a,([$82.w],y)
        cp a,#33
        jrne F13
        inc g_ok
F13:    ldw x,#g_out
        ld a,#98
        ld ($01,x),a
        ldw x,#2
        inc a
        ld (g_out,x),a
        ld a,g_out+1
        add a,g_out+2
        cp a,#197
        jrne F14
        inc g_ok
F14:    ld a,#7
        ldw y,#g_out
        ld (y),a
        ld a,g_out
        cp a,#7
        jrne F15
        inc g_ok
F15:    ld a,#21
        ldw y,#3
        ld (g_out,y),a
        ld a,g_out+3
        cp a,#21
        jrne F16
        inc g_ok
F16:    ld a,#$66
        ldw x,#g_out
        ldw $84,x
        ld [$84.w],a
        ld a,#$67
        ldw x,#2
        ld ([$84.w],x),a
        ld a,g_out
        cp a,#$66
        jrne F17
        inc g_ok
F17:    ld a,g_out+2
        cp a,#$67
        jrne F18
        inc g_ok
F18:    ld a,#$44
        pushw x
        push a
        clr a
        ld a,($01,sp)
        ld ($02,sp),a
        pop a
        popw x
        cp a,#$44
        jrne F19
        inc g_ok
F19:    ldw x,g_words
        cpw x,#$1234
        jrne F20
        inc g_ok
F20:    ldw x,#g_words
        ldw x,($02,x)
        cpw x,#$5678
        jrne F21
        inc g_ok
F21:    ldw y,#g_words
        ldw y,(y)
        cpw y,#$1234
        jrne F22
        inc g_ok
F22:    ldw y,#$ABCD
        ldw x,#g_words
        ldw (x),y
        ldw x,g_words
        cpw x,#$ABCD
        jrne F23
        inc g_ok
F23:    ldw x,#$1111
        ldw y,#g_words
        ldw ($02,y),x
        ldw y,g_words+2
        cpw y,#$1111
        jrne F24
        inc g_ok
F24:    ldw x,#g_words
        ldw $86,x
        ldw x,[$86.w]
        cpw x,#$ABCD
        jrne F25
        inc g_ok
F25:    ldw y,[$86.w]
        cpw y,#$ABCD
        jrne F26
        inc g_ok
F26:    ldw x,#$2468
        pushw x
        ldw y,($01,sp)
        popw x
        cpw y,#$2468
        jrne F27
        inc g_ok
F27:    ldw x,#$1357
        ldw y,x
        ldw x,#0
        ldw x,y
        cpw x,#$1357
        jrne F28
        inc g_ok
F28:    ldw x,#$A1B2
        ld a,xh
        cp a,#$A1
        jrne F29
        inc g_ok
F29:    ld a,xl
        cp a,#$B2
        jrne F30
        inc g_ok
F30:    ld a,#$C3
        ld yl,a
        ld a,#$D4
        ld yh,a
        cpw y,#$D4C3
        jrne F31
        inc g_ok
F31:    mov $88,#$5E
        mov $89,$88
        mov g_out,$0089
        ld a,g_out
        cp a,#$5E
        jrne F32
        inc g_ok
F32:    ld a,#$3C
        exg a,xl
        ld a,xl
        mov g_out,#$11
        exg a,g_out
        add a,g_out
        cp a,#$4D
        jrne F33
        inc g_ok
F33:    ldw x,#$1111
        ldw y,#$2222
        exgw x,y
        cpw x,#$2222
        jrne F34
        inc g_ok
F34:    clrw x
        clrw y
        exg a,yl
        tnzw x
        jrne F35
        inc g_ok
F35:    ld a,#$FF
        ld g_out,a
        clr g_out
        ld a,g_out
        jrne F36
        inc g_ok
F36:    push #$12
        push g_buf
        pop g_out
        pop a
        cp a,#$12
        jrne F37
        inc g_ok
F37:    ld a,g_out
        cp a,#11
        jrne F38
        inc g_ok
F38:    ldw y,#$7788
        pushw y
        popw x
        cpw x,#$7788
        jrne F39
        inc g_ok
F39:    ldw x,sp
        ldw y,x
        subw x,#4
        ldw sp,x
        ldw x,sp
        ldw sp,y
        addw x,#4
        ldw y,sp
        ldw g_ptr,y
        cpw x,g_ptr
        jrne F40
        inc g_ok
F40:    nop
    }
#endif
    return ok;
}
