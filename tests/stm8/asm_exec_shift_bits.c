// EXPECT: 39
// STM8 shifts, rotates, bit operations, flag instructions and conditional jumps executed on
// ucsim: SLL/SLA/SRL/SRA/RLC/RRC/SWAP/CPL/TNZ on A and memory, their word forms (SLLW/SLAW/...)
// on X and Y, RLWA/RRWA, SWAPW, BSET/BRES/BCPL/BCCM, BTJT/BTJF, SCF/RCF/CCF/RVF, SIM with
// JRM/JRNM, RIM (checked through PUSH CC: I1 set, I0 clear), and the JRxx conditions. JRM/JRNM
// aren't checked after RIM: PM0044 p.66 has JRM jump only when I1 and I0 are both set, but
// ucsim's STM8 model still takes JRM at I1=1/I0=0 (it does so for sdasstm8's encoding too).
// Each check bumps `ok`; main returns the count.
char zp[256];
char bits;
int ok;
int main() {
#if defined(__STM8__)
    zp[0] = 0;
    bits = 0;
    asm {
        ld a,#$81
        sll a
        jrnc F1
        cp a,#$02
        jrne F1
        inc g_ok+1
F1:     ld a,#$41
        sla a
        cp a,#$82
        jrne F2
        inc g_ok+1
F2:     ld a,#$81
        srl a
        jrnc F3
        cp a,#$40
        jrne F3
        inc g_ok+1
F3:     ld a,#$81
        sra a
        cp a,#$C0
        jrne F4
        inc g_ok+1
F4:     scf
        ld a,#$40
        rlc a
        cp a,#$81
        jrne F5
        inc g_ok+1
F5:     scf
        ld a,#$02
        rrc a
        cp a,#$81
        jrne F6
        inc g_ok+1
F6:     ld a,#$A5
        swap a
        cp a,#$5A
        jrne F7
        inc g_ok+1
F7:     ld a,#$0F
        cpl a
        cp a,#$F0
        jrne F8
        inc g_ok+1
F8:     clr a
        tnz a
        jrne F9
        inc g_ok+1
F9:     mov $A0,#$C1
        sll $A0
        srl $A0
        rlc $A0
        rrc $A0
        swap $A0
        cpl $A0
        ld a,$A0
        cp a,#$EB
        jrne F10
        inc g_ok+1
F10:    mov g_bits,#$90
        ldw x,#g_bits
        sra (x)
        ld a,g_bits
        cp a,#$C8
        jrne F11
        inc g_ok+1
F11:    ldw x,#$8001
        sllw x
        jrnc F12
        cpw x,#$0002
        jrne F12
        inc g_ok+1
F12:    ldw y,#$4001
        slaw y
        cpw y,#$8002
        jrne F12b
        inc g_ok+1
F12b:   ldw y,#$8001
        srlw y
        cpw y,#$4000
        jrne F13
        inc g_ok+1
F13:    ldw x,#$8002
        sraw x
        cpw x,#$C001
        jrne F14
        inc g_ok+1
F14:    scf
        ldw x,#$4000
        rlcw x
        cpw x,#$8001
        jrne F15
        inc g_ok+1
F15:    rcf
        ldw y,#$0003
        rrcw y
        jrnc F16
        cpw y,#$0001
        jrne F16
        inc g_ok+1
F16:    ldw x,#$1234
        swapw x
        cpw x,#$3412
        jrne F17
        inc g_ok+1
F17:    ldw x,#$00FF
        cplw x
        cpw x,#$FF00
        jrne F18
        inc g_ok+1
F18:    ldw x,#$1234
        ld a,#$56
        rlwa x
        cpw x,#$3456
        jrne F19
        cp a,#$12
        jrne F19
        inc g_ok+1
F19:    ldw y,#$1234
        ld a,#$56
        rrwa y,a
        cpw y,#$5612
        jrne F20
        cp a,#$34
        jrne F20
        inc g_ok+1
F20:    clr g_bits
        bset g_bits,#7
        bset g_bits,#0
        bres g_bits,#7
        bcpl g_bits,#3
        ld a,g_bits
        cp a,#$09
        jrne F21
        inc g_ok+1
F21:    scf
        bccm g_bits,#6
        rcf
        bccm g_bits,#0
        ld a,g_bits
        cp a,#$48
        jrne F22
        inc g_ok+1
F22:    btjt g_bits,#6,T23
        jra F23
T23:    btjf g_bits,#0,T23b
        jra F23
T23b:   inc g_ok+1
F23:    btjt g_bits,#1,F24
        jrc F24
        inc g_ok+1
F24:    rcf
        ccf
        jrnc F25
        inc g_ok+1
F25:    ld a,#$7F
        inc a
        rvf
        jrv F26
        inc g_ok+1
F26:    sim
        jrnm F27
        jrm T27
        jra F27
T27:    rim
        push cc
        pop a
        and a,#$28
        cp a,#$20
        jrne F27
        inc g_ok+1
F27:    ld a,#1
        cp a,#2
        jrsgt F28
        jrsle T28
        jra F28
T28:    inc g_ok+1
F28:    ld a,#$80
        cp a,#1
        jrugt T29
        jra F29
T29:    jrslt T29b
        jra F29
T29b:   inc g_ok+1
F29:    ld a,#5
        cp a,#5
        jrne F30
        jrsgt F30
        jrugt F30
        jrule T30
        jra F30
T30:    inc g_ok+1
F30:    ld a,#$90
        tnz a
        jrpl F31
        jrmi T31
        jra F31
T31:    inc g_ok+1
F31:    jrf F32
        jrt T32
        jra F32
T32:    inc g_ok+1
F32:    ld a,#3
        cp a,#4
        jrc T33
        jra F33
T33:    jrult T33b
        jra F33
T33b:   inc g_ok+1
F33:    ld a,#4
        cp a,#3
        jrnc T34
        jra F34
T34:    jruge T34b
        jra F34
T34b:   inc g_ok+1
F34:    ld a,#$80
        cp a,#$7F
        jrsge F35
        inc g_ok+1
F35:    ld a,#$7F
        cp a,#$80
        jrsgt T36
        jra F36
T36:    inc g_ok+1
F36:    mov $A1,#3
        ldw x,#$00A1
        tnz (x)
        jreq F37
        sll ($00,x)
        sll ($A1)
        ld a,$A1
        cp a,#12
        jrne F37
        inc g_ok+1
F37:    ldw y,#$00A0
        clr ($01,y)
        tnz ($01,y)
        jrne F38
        inc g_ok+1
F38:    nop
    }
#endif
    return ok;
}
