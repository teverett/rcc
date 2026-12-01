// EXPECT: 1
// INT n, INT3, INTO (taken when OF is set, skipped otherwise) and IRET through handlers this
// program installs in the interrupt vector table; PUSHF/POPF, LAHF/SAHF and the CLC/STC/CMC/
// CLD/STD/CLI/STI flag instructions.
int hits;
int saved[4];
int f;

int main() {
#if defined(__8086__)
    asm {
        cli
        mov ax, [0x200]
        mov [g_saved], ax
        mov ax, [0x0c]
        mov [g_saved+2], ax
        mov ax, [0x10]
        mov [g_saved+4], ax
        mov word [0x200], x_int80
        mov word [0x202], 0
        mov word [0x0c], x_int3
        mov word [0x0e], 0
        mov word [0x10], x_into
        mov word [0x12], 0
        sti
        mov word [g_hits], 0
        int 0x80
        int3
        int 3
        mov al, 0x7f
        add al, 1
        into
        mov al, 1
        add al, 1
        into
        xor cx, cx
        stc
        cmc
        jc x_c1
        or cx, 1
    x_c1:
        stc
        pushf
        clc
        popf
        jnc x_c2
        or cx, 2
    x_c2:
        mov ah, 0x01
        sahf
        mov ah, 0
        lahf
        and ah, 1
        jz x_c3
        or cx, 4
    x_c3:
        std
        pushf
        pop ax
        cld
        test ax, 0x400
        jz x_c4
        or cx, 8
    x_c4:
        mov [g_f], cx
        cli
        mov ax, [g_saved]
        mov [0x200], ax
        sti
        jmp x_end
    x_int80:
        add word [g_hits], 1
        iret
    x_int3:
        add word [g_hits], 10
        iret
    x_into:
        add word [g_hits], 100
        iret
    x_end:
    }
#endif
    if (hits != 121) return 10;
    if (f != 15) return 11;
    return 1;
}
