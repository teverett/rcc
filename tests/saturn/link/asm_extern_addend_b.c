extern int arr[4];
int counter;
int dest[3];
int copyThird(void) {
    int v = 0;
#if defined(__SATURN__)
    asm {
        ld a, [G_arr+8]
        mov c, G_dest+4
        st [c], a
        st [G_counter+0], 0
    }
#endif
    v = dest[1];
    return v;
}
