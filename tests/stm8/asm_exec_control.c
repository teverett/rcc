// EXPECT: 40
// STM8 control transfer executed on ucsim: CALL and JP in every addressing mode (long, (x)/(y),
// short/long offset, [ptr.w], ([ptr.w],x), ([ptr.w],y)), CALLR, JRA, CALLF/RETF and JPF (extended
// address and [ptr.e]), INT used as a jump, TRAP returning through the vector table's IRET handler,
// and LDF in every addressing mode. Each subroutine call or jump target bumps `ok`; main returns
// the count.
char zp[256];
char buf[4] = {11, 22, 33, 44};
int ptr;
char eptr[3];
char out[2];
int ok;
int main() {
#if defined(__STM8__)
    zp[0] = 0;
    ptr = 0;
    eptr[0] = 0;
    out[0] = 0;
    if (buf[0] != 11) return 0;
    asm {
        jra Start
Sub:    inc g_ok+1
        ret
SubF:   inc g_ok+1
        retf
Start:  callr Sub
        call Sub
        ldw x,#Sub
        call (x)
        ldw y,#Sub
        call (y)
        ldw x,#Sub-$10
        call ($10,x)
        ldw y,#Sub-$20
        call ($20,y)
        ldw x,#2
        call (Sub-2,x)
        ldw y,#3
        call (Sub-3,y)
        ldw x,#Sub
        ldw $B0,x
        ldw g_ptr,x
        call [$B0.w]
        call [g_ptr.w]
        clrw x
        clrw y
        call ([$B0.w],x)
        call ([g_ptr.w],x)
        call ([$B0.w],y)
        callf SubF
        clr g_eptr
        ldw x,#SubF
        ldw g_eptr+1,x
        callf [g_eptr.e]
        jp J1
        nop
J1:     inc g_ok+1
        ldw x,#J2
        jp (x)
        nop
J2:     inc g_ok+1
        ldw y,#J3
        jp (y)
        nop
J3:     inc g_ok+1
        ldw x,#J4-$40
        jp ($40,x)
        nop
J4:     inc g_ok+1
        ldw y,#J5-$40
        jp ($40,y)
        nop
J5:     inc g_ok+1
        ldw x,#1
        jp (J6-1,x)
        nop
J6:     inc g_ok+1
        ldw y,#1
        jp (J7-1,y)
        nop
J7:     inc g_ok+1
        ldw x,#J8
        ldw $B2,x
        jp [$B2.w]
        nop
J8:     inc g_ok+1
        ldw x,#J9
        ldw g_ptr,x
        jp [g_ptr.w]
        nop
J9:     inc g_ok+1
        ldw x,#J10
        ldw $B2,x
        clrw x
        jp ([$B2.w],x)
        nop
J10:    inc g_ok+1
        ldw x,#J11
        ldw g_ptr,x
        clrw x
        jp ([g_ptr.w],x)
        nop
J11:    inc g_ok+1
        ldw x,#J12
        ldw $B2,x
        clrw y
        jp ([$B2.w],y)
        nop
J12:    inc g_ok+1
        jpf J13
        nop
J13:    inc g_ok+1
        ldw x,#J14
        ldw g_eptr+1,x
        jpf [g_eptr.e]
        nop
J14:    inc g_ok+1
        int J15
        nop
J15:    inc g_ok+1
        jra J16
        nop
J16:    inc g_ok+1
        ldw x,sp
        trap
        ldw y,sp
        ldw g_ptr,y
        cpw x,g_ptr
        jrne K1
        inc g_ok+1
K1:     ldf a,g_buf+1
        cp a,#22
        jrne K2
        inc g_ok+1
K2:     ldw x,#2
        ldf a,(g_buf,x)
        cp a,#33
        jrne K3
        inc g_ok+1
K3:     ldw y,#3
        ldf a,(g_buf,y)
        cp a,#44
        jrne K4
        inc g_ok+1
K4:     ldw x,#g_buf
        ldw g_eptr+1,x
        ldf a,[g_eptr.e]
        cp a,#11
        jrne K5
        inc g_ok+1
K5:     ldw x,#1
        ldf a,([g_eptr.e],x)
        cp a,#22
        jrne K6
        inc g_ok+1
K6:     ldw y,#2
        ldf a,([g_eptr.e],y)
        cp a,#33
        jrne K7
        inc g_ok+1
K7:     ld a,#$71
        ldf g_out,a
        ld a,#$72
        ldw x,#1
        ldf (g_out,x),a
        ld a,g_out
        add a,g_out+1
        cp a,#$E3
        jrne K8
        inc g_ok+1
K8:     ldw x,#g_out
        ldw g_eptr+1,x
        ld a,#5
        ldf [g_eptr.e],a
        ld a,#6
        ldw x,#1
        ldf ([g_eptr.e],x),a
        ld a,#7
        ldw y,#0
        ldf ([g_eptr.e],y),a
        ld a,#8
        ldf (g_out,y),a
        ld a,g_out
        add a,g_out+1
        cp a,#14
        jrne K9
        inc g_ok+1
K9:     nop
    }
#endif
    return ok;
}
