// Every general addressing mode, read and written through real memory: register deferred,
// autoincrement and autodecrement (stepping by the operand size: byte, longword, quadword,
// octaword), autoincrement deferred, byte/word/longword displacement and displacement deferred,
// absolute, PC relative and PC relative deferred, short literal and immediate (S^#, I^#), and
// index mode on each indexable base, scaled by the operand size.
// EXPECT_BYTES: d0 61 52
// EXPECT_BYTES: d0 91 53
// EXPECT_BYTES: d0 c1 0c 00 ef
// EXPECT_BYTES: d0 e1 10 00 00 00 ef
// EXPECT_BYTES: d0 b1 00 ef
// EXPECT_BYTES: d0 42 61 ef
// EXPECT_BYTES: d0 8f 05 00 00 00 ef
// EXPECT_BYTES: 7d 81 54
// EXPECT_BYTES: d0 42 91 ef
// EXPECT_REG: r0 00000000
int out[28];
int want[28] = {10, 20, 8, 40, 30, 4, 60, 30, 70,
                40, 50, 60, 5, 5, 60, 0x33, 0x0303, 16, 60,
                70, 20, 80, 90, 77, 66, 1, 50, 3};
int tab[8] = {10, 20, 30, 40, 50, 60, 70, 80};
char bytes[4] = {1, 2, 3, 4};
short words[4] = {0x101, 0x202, 0x303, 0x404};
int ptr;
int ptrs[2];
int big[100];
int main() {
    int i;
#if defined(__VAX__)
    asm {
        moval g_tab,r1
        movl (r1),r2
        movl r2,g_out
        movl (r1)+,r2
        movl (r1)+,r3
        movl r3,g_out+4
        moval g_tab,r4
        subl3 r4,r1,g_out+8
        ; -(Rn) steps back by the operand size
        moval g_tab+16,r1
        movl -(r1),g_out+12
        movl -(r1),g_out+16
        moval g_tab+16,r4
        subl3 r1,r4,r5
        divl3 #2,r5,g_out+20
        ; @(Rn)+: a table of addresses
        moval g_tab+20,g_ptrs
        moval g_tab+8,g_ptrs+4
        moval g_ptrs,r1
        movl @(r1)+,r3
        movl r3,g_out+24
        movl @(r1)+,g_out+28
        ; displacements: byte, word, longword, deferred
        moval g_tab,r1
        movl 24(r1),g_out+32
        movl W^12(r1),g_out+36
        movl L^16(r1),g_out+40
        moval g_tab+20,g_ptr
        moval g_ptr,r1
        movl @0(r1),g_out+44
        ; literal and immediate
        movl S^#5,g_out+48
        movl I^#5,g_out+52
        ; PC relative and PC relative deferred, absolute
        movl @g_ptr,g_out+56
        movb @#g_bytes+2,r1
        movzbl r1,r1
        mull3 #17,r1,g_out+60
        movw @#g_words+4,r1
        bicl3 #-65536,r1,r2
        movzwl r2,r2
        movl r2,g_out+64
        ; autoincrement steps 1 for a byte, 8 for a quadword, 16 for an octaword
        moval g_tab,r1
        movo (r1)+,r4
        moval g_tab,r2
        subl3 r2,r1,g_out+68
        movq (r1)+,r4
        movl r5,g_out+72
        ; index mode, scaled by the operand size
        movl #6,r2
        movl g_tab[r2],g_out+76
        moval g_tab,r1
        movl #1,r2
        movl (r1)[r2],g_out+80
        movl #3,r2
        movq @#g_tab[r2],r4
        movl r5,g_out+84
        movl #2,r2
        movl #90,(r1)[r2]
        movl g_tab+8,g_out+88
        movl #77,g_big+396
        movl #99,r2
        movl g_big[r2],g_out+92
        movl #66,r3
        movl #50,r2
        movl r3,@#g_big[r2]
        movl g_big+200,g_out+96
        movl #3,r2
        movb g_bytes[r2],r3
        movb (r1),r4
        subb3 #3,r3,r5
        cvtbl r5,g_out+100
        moval g_ptrs,r1
        movl #4,g_ptrs
        movl #0,r2
        clrl r2
        moval g_tab,g_ptrs
        movl #4,r2
        movl @(r1)+[r2],g_out+104
        moval g_words+8,r1
        movl #-1,r2
        movw -(r1)[r2],r3
        movzwl r3,r3
        divl3 #0x101,r3,g_out+108
    }
#endif
    for (i = 0; i < 28; i++) {
        if (out[i] != want[i]) return i + 1;
    }
    return 0;
}
