int out1, out2;
int scaled(void) {
#if defined(__SATURN__)
    asm {
        goto past
k_scale = 1200
k_item = 37
cell:
        dw k_item
past:
        mov a, k_scale
        st [G_out1], a
        ld a, [cell]
        st [G_out2], a
    }
#endif
    return out1;
}
int tableValue(void) { return out2; }
