// EXPECT: 1
// Near and far CALL/JMP in every form (direct, through a register, through memory, far
// direct and far indirect), RET/RETF with and without a pop count, LOOP/LOOPE/LOOPNE/JCXZ,
// and a short JMP.
int trace;
int counts[3];
int ptrs[2];

int main() {
#if defined(__8086__)
    asm {
        mov word [g_trace], 0
        call x_near
        mov ax, x_near
        call ax
        mov word [g_ptrs], x_near
        call [g_ptrs]
        call 0:x_far
        mov word [g_ptrs], x_far
        mov word [g_ptrs+2], 0
        call far [g_ptrs]
        push ax
        push ax
        call x_pop4
        jmp short x_after
        mov word [g_trace], 999
    x_after:
        mov word [g_ptrs], x_jmpmem
        jmp [g_ptrs]
        mov word [g_trace], 998
    x_jmpmem:
        mov word [g_ptrs], x_jmpfar
        jmp far [g_ptrs]
        mov word [g_trace], 997
    x_jmpfar:
        jmp 0:x_jmpdirect
        mov word [g_trace], 996
    x_jmpdirect:
        mov bx, x_jmpreg
        jmp bx
        mov word [g_trace], 995
    x_jmpreg:
        mov cx, 5
        xor ax, ax
    x_loop:
        add ax, 2
        loop x_loop
        mov [g_counts], ax
        mov cx, 10
        mov bx, 0
    x_loope:
        inc bx
        cmp bx, 3
        loopne x_loope
        mov [g_counts+2], cx
        xor cx, cx
        mov ax, 7
        jcxz x_zero
        mov ax, 8
    x_zero:
        mov [g_counts+4], ax
        jmp x_done
    x_near:
        add word [g_trace], 1
        ret
    x_far:
        add word [g_trace], 100
        retf
    x_pop4:
        add word [g_trace], 1000
        ret 4
    x_done:
    }
#endif
    if (trace != 1203) return 10;
    if (counts[0] != 10) return 11;
    if (counts[1] != 7) return 12;
    if (counts[2] != 7) return 13;
    return 1;
}
