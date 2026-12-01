// EXPECT: 100
//
// Control flow through asm { }: displacement branches forward and backward (relative to the
// branch's fetch packet), a register branch, B IRP/B NRP through MVC-written return pointers,
// every C67x predicate register with both senses, the 5 branch delay slots (which execute
// whether or not the branch is taken), a multi-cycle NOP cut short by a completing branch, and
// MVC round trips through the control registers.
int r[16];

int main() {
    asm {
        mvkl g_r,a10
        mvkh g_r,a10
        zero .L1 a3
        mvk .S1 5,a1
t_loop:
        [a1] b .S1 t_loop
        add .L1 a3,a1,a3
        sub .L1 a1,1,a1
        nop 3
        stw .D1 a3,*+a10[0]
        b .S2 t_skip
        mvk .S1 11,a4
        nop 4
        mvk .S1 99,a4
t_skip:
        stw .D1 a4,*+a10[1]
        mvkl t_reg,b5
        mvkh t_reg,b5
        b .S2 b5
        nop 5
        mvk .S1 99,a5
t_reg:
        mvk .S1 22,a5
        stw .D1 a5,*+a10[2]
        zero .L2 b0
        mvk .S2 1,b1
        zero .L2 b2
        mvk .S1 1,a1
        zero .L1 a2
        zero .L1 a6
        [b0] add .L1 1,a6,a6
        [!b0] add .L1 2,a6,a6
        [b1] add .L1 4,a6,a6
        [!b1] add .L1 8,a6,a6
        [b2] add .L1 15,a6,a6
        [!b2] add .L1 4,a6,a6
        [a1] add .L1 8,a6,a6
        [!a1] add .L1 15,a6,a6
        [a2] add .L1 15,a6,a6
        [!a2] add .L1 -1,a6,a6
        stw .D1 a6,*+a10[3]
        mvkl t_irp,b6
        mvkh t_irp,b6
        mvc .S2 b6,irp
        mvc .S2 irp,b7
        b .S2 irp
        nop 5
        mvk .S1 99,a7
t_irp:
        mvk .S1 33,a7
        stw .D1 a7,*+a10[4]
        sub .L2 b7,b6,b7
        stw .D1 b7,*+a10[5]
        mvkl t_nrp,b6
        mvkh t_nrp,b6
        mvc .S2X a10,nrp
        mvc .S2 b6,nrp
        b .S2 nrp
        nop 5
        mvk .S1 99,a8
t_nrp:
        mvk .S1 44,a8
        stw .D1 a8,*+a10[6]
        mvk .S1 0,a9
        b .S1 t_nop
        add .L1 1,a9,a9
        nop 9
        add .L1 10,a9,a9
t_nop:
        stw .D1 a9,*+a10[7]
        mvk .S2 0x123,b8
        mvc .S2 b8,ier
        mvc .S2 b8,istp
        mvc .S2X a10,fadcr
        mvc .S2 ier,b9
        mvc .S2 istp,b10
        mvc .S2 fadcr,b11
        stw .D1 b9,*+a10[8]
        stw .D1 b10,*+a10[9]
        sub .L2X b11,a10,b11
        stw .D1 b11,*+a10[10]
    }
    if (r[0] != 15) return 1;
    if (r[1] != 11) return 2;
    if (r[2] != 22) return 3;
    if (r[3] != 2 + 4 + 4 + 8 - 1) return 4;
    if (r[4] != 33) return 5;
    if (r[5] != 0) return 6;
    if (r[6] != 44) return 7;
    if (r[7] != 1) return 8;
    if (r[8] != 0x123) return 9;
    if (r[9] != 0x123) return 10;
    if (r[10] != 0) return 11;
    return 100;
}
