#include "msx.h"

// Register staging for the BIOS calls. B, C, D and E have no `ld r,(nn)` form, so they are loaded
// through HL with the assembler's `m` name for (HL). A flag result is turned into a byte right
// after the call: `sbc a, a` gives 255 when carry is set and 0 when it is clear, and
// `push af` / `pop hl` copies F into L.
unsigned char rt_a;
unsigned char rt_b;
unsigned char rt_c;
unsigned char rt_e;
unsigned int rt_hl;
unsigned int rt_de;
unsigned int rt_bc;

// --- Console and screen text ---

void msx_putc(char c) {
    rt_a = c;
    asm {
        ld a, [g_rt_a]
        call 162  ; CHPUT, $00A2
    }
}

void msx_puts(char *s) {
    int i;
    i = 0;
    while (s[i] != 0) {
        msx_putc(s[i]);
        i = i + 1;
    }
}

char msx_getc() {
    asm {
        call 159  ; CHGET, $009F
        ld [g_rt_a], a
    }
    return rt_a;
}

unsigned char msx_kbhit() {
    asm {
        call 156  ; CHSNS, $009C
        push af
        pop hl
        ld a, l
        ld [g_rt_a], a
    }
    if (rt_a & 64) return 0;
    return 1;
}

void msx_kill_buffer() {
    asm {
        call 342  ; KILBUF, $0156
    }
}

void msx_cls() {
    asm {
        xor a
        call 195  ; CLS, $00C3 - runs only with Z set
    }
}

void msx_locate(unsigned char column, unsigned char row) {
    rt_hl = (column << 8) | row;
    asm {
        ld hl, [g_rt_hl]
        call 198  ; POSIT, $00C6
    }
}

void msx_beep() {
    asm {
        call 192  ; BEEP, $00C0
    }
}

unsigned char msx_break_pressed() {
    asm {
        call 183  ; BREAKX, $00B7
        sbc a, a
        ld [g_rt_a], a
    }
    if (rt_a) return 1;
    return 0;
}

void msx_init_fnkeys() {
    asm {
        call 62  ; INIFNK, $003E
    }
}

void msx_show_fnkeys() {
    asm {
        call 207  ; DSPFNK, $00CF
    }
}

void msx_hide_fnkeys() {
    asm {
        call 204  ; ERAFNK, $00CC
    }
}

// --- Keyboard and joystick ---

unsigned char msx_keyboard_row(unsigned char row) {
    rt_a = row;
    asm {
        ld a, [g_rt_a]
        call 321  ; SNSMAT, $0141
        ld [g_rt_a], a
    }
    return rt_a;
}

unsigned char msx_joystick(unsigned char stick) {
    rt_a = stick;
    asm {
        ld a, [g_rt_a]
        call 213  ; GTSTCK, $00D5
        ld [g_rt_a], a
    }
    return rt_a;
}

unsigned char msx_trigger(unsigned char trigger) {
    rt_a = trigger;
    asm {
        ld a, [g_rt_a]
        call 216  ; GTTRIG, $00D8
        ld [g_rt_a], a
    }
    if (rt_a) return 1;
    return 0;
}

unsigned char msx_paddle(unsigned char paddle) {
    rt_a = paddle;
    asm {
        ld a, [g_rt_a]
        call 222  ; GTPDL, $00DE
        ld [g_rt_a], a
    }
    return rt_a;
}

unsigned char msx_touchpad(unsigned char function) {
    rt_a = function;
    asm {
        ld a, [g_rt_a]
        call 219  ; GTPAD, $00DB
        ld [g_rt_a], a
    }
    return rt_a;
}

// --- VDP ---

void msx_vdp_write_reg(unsigned char reg, unsigned char value) {
    rt_c = reg;
    rt_b = value;
    asm {
        ld hl, g_rt_c
        ld c, m
        ld hl, g_rt_b
        ld b, m
        call 71  ; WRTVDP, $0047
    }
}

unsigned char msx_vdp_status() {
    asm {
        call 318  ; RDVDP, $013E
        ld [g_rt_a], a
    }
    return rt_a;
}

void msx_vram_write(unsigned int addr, unsigned char value) {
    rt_hl = addr;
    rt_a = value;
    asm {
        ld hl, [g_rt_hl]
        ld a, [g_rt_a]
        call 77  ; WRTVRM, $004D
    }
}

unsigned char msx_vram_read(unsigned int addr) {
    rt_hl = addr;
    asm {
        ld hl, [g_rt_hl]
        call 74  ; RDVRM, $004A
        ld [g_rt_a], a
    }
    return rt_a;
}

void msx_vram_fill(unsigned int addr, unsigned char value, unsigned int count) {
    rt_hl = addr;
    rt_a = value;
    rt_bc = count;
    asm {
        ld hl, [g_rt_hl]
        ld bc, [g_rt_bc]
        ld a, [g_rt_a]
        call 86  ; FILVRM, $0056
    }
}

void msx_ram_to_vram(unsigned char *src, unsigned int vram_addr, unsigned int count) {
    rt_hl = src;
    rt_de = vram_addr;
    rt_bc = count;
    asm {
        ld hl, [g_rt_hl]
        ld de, [g_rt_de]
        ld bc, [g_rt_bc]
        call 92  ; LDIRVM, $005C
    }
}

void msx_vram_to_ram(unsigned int vram_addr, unsigned char *dst, unsigned int count) {
    rt_hl = vram_addr;
    rt_de = dst;
    rt_bc = count;
    asm {
        ld hl, [g_rt_hl]
        ld de, [g_rt_de]
        ld bc, [g_rt_bc]
        call 89  ; LDIRMV, $0059
    }
}

void msx_screen_off() {
    asm {
        call 65  ; DISSCR, $0041
    }
}

void msx_screen_on() {
    asm {
        call 68  ; ENASCR, $0044
    }
}

void msx_screen_mode(unsigned char mode) {
    rt_a = mode;
    asm {
        ld a, [g_rt_a]
        call 95  ; CHGMOD, $005F
    }
}

void msx_init_text_mode() {
    asm {
        call 108  ; INITXT, $006C
    }
}

void msx_init_text32_mode() {
    asm {
        call 111  ; INIT32, $006F
    }
}

void msx_init_graphics_mode() {
    asm {
        call 114  ; INIGRP, $0072
    }
}

void msx_init_multicolor_mode() {
    asm {
        call 117  ; INIMLT, $0075
    }
}

void msx_set_colors(unsigned char fg, unsigned char bg, unsigned char border) {
    rt_a = fg;
    asm {
        ld a, [g_rt_a]
        ld [62441], a  ; FORCLR, $F3E9
    }
    rt_a = bg;
    asm {
        ld a, [g_rt_a]
        ld [62442], a  ; BAKCLR, $F3EA
    }
    rt_a = border;
    asm {
        ld a, [g_rt_a]
        ld [62443], a  ; BDRCLR, $F3EB
        ld a, [64687]  ; SCRMOD, $FCAF
        call 98        ; CHGCLR, $0062
    }
}

void msx_graphics_putc(char c) {
    rt_a = c;
    asm {
        ld a, [g_rt_a]
        call 141  ; GRPPRT, $008D
    }
}

// --- Sprites ---

void msx_clear_sprites() {
    asm {
        call 105  ; CLRSPR, $0069
    }
}

unsigned int msx_sprite_pattern_addr(unsigned char pattern) {
    rt_a = pattern;
    asm {
        ld a, [g_rt_a]
        call 132  ; CALPAT, $0084
        ld [g_rt_hl], hl
    }
    return rt_hl;
}

unsigned int msx_sprite_attr_addr(unsigned char sprite) {
    rt_a = sprite;
    asm {
        ld a, [g_rt_a]
        call 135  ; CALATR, $0087
        ld [g_rt_hl], hl
    }
    return rt_hl;
}

unsigned char msx_sprite_size() {
    asm {
        call 138  ; GSPSIZ, $008A
        ld [g_rt_a], a
    }
    return rt_a;
}

// --- PSG ---

void msx_psg_write(unsigned char reg, unsigned char value) {
    rt_a = reg;
    rt_e = value;
    asm {
        ld hl, g_rt_e
        ld e, m
        ld a, [g_rt_a]
        call 147  ; WRTPSG, $0093
    }
}

unsigned char msx_psg_read(unsigned char reg) {
    rt_a = reg;
    asm {
        ld a, [g_rt_a]
        call 150  ; RDPSG, $0096
        ld [g_rt_a], a
    }
    return rt_a;
}

void msx_psg_init() {
    asm {
        call 144  ; GICINI, $0090
    }
}

void msx_sound_bit(unsigned char on) {
    rt_a = on;
    asm {
        ld a, [g_rt_a]
        call 309  ; CHGSND, $0135
    }
}

// --- Printer ---

unsigned char msx_lpt_putc(char c) {
    rt_a = c;
    asm {
        ld a, [g_rt_a]
        call 165  ; LPTOUT, $00A5
        sbc a, a
        ld [g_rt_a], a
    }
    if (rt_a) return 0;
    return 1;
}

unsigned char msx_lpt_ready() {
    asm {
        call 168  ; LPTSTT, $00A8
        ld [g_rt_a], a
    }
    if (rt_a) return 1;
    return 0;
}

// --- Cassette ---

unsigned char msx_tape_read_header() {
    asm {
        call 225  ; TAPION, $00E1
        sbc a, a
        ld [g_rt_a], a
    }
    if (rt_a) return 0;
    return 1;
}

int msx_tape_read() {
    asm {
        call 228  ; TAPIN, $00E4
        ld [g_rt_b], a
        sbc a, a
        ld [g_rt_a], a
    }
    if (rt_a) return -1;
    return rt_b;
}

void msx_tape_read_end() {
    asm {
        call 231  ; TAPIOF, $00E7
    }
}

unsigned char msx_tape_write_header(unsigned char long_header) {
    rt_a = long_header;
    asm {
        ld a, [g_rt_a]
        call 234  ; TAPOON, $00EA
        sbc a, a
        ld [g_rt_a], a
    }
    if (rt_a) return 0;
    return 1;
}

unsigned char msx_tape_write(unsigned char value) {
    rt_a = value;
    asm {
        ld a, [g_rt_a]
        call 237  ; TAPOUT, $00ED
        sbc a, a
        ld [g_rt_a], a
    }
    if (rt_a) return 0;
    return 1;
}

void msx_tape_write_end() {
    asm {
        call 240  ; TAPOOF, $00F0
    }
}

void msx_tape_motor(unsigned char code) {
    rt_a = code;
    asm {
        ld a, [g_rt_a]
        call 243  ; STMOTR, $00F3
    }
}

// --- System ---

void msx_caps_lamp(unsigned char on) {
    rt_a = on;
    asm {
        ld a, [g_rt_a]
        call 306  ; CHGCAP, $0132
    }
}

unsigned char msx_primary_slots() {
    asm {
        call 312  ; RSLREG, $0138
        ld [g_rt_a], a
    }
    return rt_a;
}

unsigned char msx_slot_read(unsigned char slot, unsigned int addr) {
    rt_a = slot;
    rt_hl = addr;
    asm {
        ld hl, [g_rt_hl]
        ld a, [g_rt_a]
        call 12  ; RDSLT, $000C
        ld [g_rt_a], a
    }
    return rt_a;
}

void msx_slot_write(unsigned char slot, unsigned int addr, unsigned char value) {
    rt_a = slot;
    rt_hl = addr;
    rt_e = value;
    asm {
        ld hl, g_rt_e
        ld e, m
        ld hl, [g_rt_hl]
        ld a, [g_rt_a]
        call 20  ; WRSLT, $0014
    }
}

unsigned int msx_jiffy() {
    asm {
        ld hl, [64670]  ; JIFFY, $FC9E
        ld [g_rt_hl], hl
    }
    return rt_hl;
}
