#include "gamegear.h"

// Staging cell for a port I/O instruction's byte: `asm { }` can't address a local or parameter.
unsigned char rt_a;
unsigned char gg_regs[11];

void gg_vdp_write_byte(unsigned char value) {
    rt_a = value;
    asm {
        ld a, [g_rt_a]
        out [190], a  ; VDP data port, $BE
    }
}

unsigned char gg_vdp_read_byte() {
    asm {
        in a, [190]  ; VDP data port, $BE
        ld [g_rt_a], a
    }
    return rt_a;
}

void gg_vdp_out_ctrl(unsigned char value) {
    rt_a = value;
    asm {
        ld a, [g_rt_a]
        out [191], a  ; VDP control/status port, $BF
    }
}

unsigned char gg_vdp_in_ctrl() {
    asm {
        in a, [191]  ; VDP control/status port, $BF
        ld [g_rt_a], a
    }
    return rt_a;
}

void gg_vdp_write_reg(unsigned char reg, unsigned char value) {
    if (reg < 11) gg_regs[reg] = value;
    gg_vdp_out_ctrl(value);
    gg_vdp_out_ctrl(reg | 128);
}

unsigned char gg_vdp_reg(unsigned char reg) {
    if (reg < 11) return gg_regs[reg];
    return 0;
}

void gg_vdp_set_write_address(unsigned int addr) {
    gg_vdp_out_ctrl(addr & 255);
    gg_vdp_out_ctrl(((addr >> 8) & 63) | 64);
}

void gg_vdp_set_read_address(unsigned int addr) {
    gg_vdp_out_ctrl(addr & 255);
    gg_vdp_out_ctrl((addr >> 8) & 63);
}

void gg_vdp_set_cram_address(unsigned char addr) {
    gg_vdp_out_ctrl(addr & 63);
    gg_vdp_out_ctrl(192);
}

void gg_vdp_write(unsigned int addr, unsigned char *data, unsigned int count) {
    unsigned int i;
    gg_vdp_set_write_address(addr);
    i = 0;
    while (i < count) {
        gg_vdp_write_byte(data[i]);
        i = i + 1;
    }
}

void gg_vdp_fill(unsigned int addr, unsigned char value, unsigned int count) {
    unsigned int i;
    gg_vdp_set_write_address(addr);
    i = 0;
    while (i < count) {
        gg_vdp_write_byte(value);
        i = i + 1;
    }
}

void gg_vdp_init() {
    unsigned char i;
    gg_vdp_write_reg(1, 0);      // display off while VRAM is cleared
    gg_vdp_write_reg(0, 4);      // Mode 4
    gg_vdp_write_reg(2, 255);    // name table at $3800
    gg_vdp_write_reg(3, 255);
    gg_vdp_write_reg(4, 255);
    gg_vdp_write_reg(5, 255);    // sprite attribute table at $3F00
    gg_vdp_write_reg(6, 251);    // sprite patterns at $0000
    gg_vdp_write_reg(7, 0);
    gg_vdp_write_reg(8, 0);
    gg_vdp_write_reg(9, 0);
    gg_vdp_write_reg(10, 255);
    gg_vdp_fill(0, 0, 16384);
    gg_vdp_set_cram_address(0);
    i = 0;
    while (i < 64) {
        gg_vdp_write_byte(0);
        i = i + 1;
    }
    gg_sprite_end(0);
    gg_vdp_display(1);
}

void gg_vdp_display(unsigned char on) {
    if (on) {
        gg_vdp_write_reg(1, gg_regs[1] | 64);
    } else {
        gg_vdp_write_reg(1, gg_regs[1] & 191);
    }
}

void gg_vdp_sprite_size(unsigned char tall, unsigned char zoom) {
    unsigned char flags;
    flags = gg_regs[1] & 252;
    if (tall) flags = flags | 2;
    if (zoom) flags = flags | 1;
    gg_vdp_write_reg(1, flags);
}

void gg_vdp_set_scroll(unsigned char x, unsigned char y) {
    gg_vdp_write_reg(8, x);
    gg_vdp_write_reg(9, y);
}

void gg_vdp_set_backdrop(unsigned char index) { gg_vdp_write_reg(7, index & 15); }

unsigned int gg_rgb(unsigned char r, unsigned char g, unsigned char b) {
    unsigned int color;
    color = b & 15;
    color = (color << 8) | ((g & 15) << 4) | (r & 15);
    return color;
}

void gg_vdp_set_color(unsigned char index, unsigned int color) {
    gg_vdp_set_cram_address((index & 31) << 1);
    gg_vdp_write_byte(color & 255);
    gg_vdp_write_byte((color >> 8) & 15);
}

void gg_vdp_set_tile_pattern(unsigned int tile, unsigned char *rows) {
    gg_vdp_write(GG_PATTERN_BASE + ((tile & 511) << 5), rows, 32);
}

void gg_vdp_set_tile(unsigned char col, unsigned char row, unsigned int entry) {
    unsigned int offset;
    offset = row;
    offset = (offset << 5) + (col & 31);
    gg_vdp_set_write_address(GG_NAME_TABLE + (offset << 1));
    gg_vdp_write_byte(entry & 255);
    gg_vdp_write_byte((entry >> 8) & 31);
}

void gg_sprite_set(unsigned char n, unsigned char x, unsigned char y, unsigned char pattern) {
    unsigned int slot;
    slot = n & 63;
    gg_vdp_set_write_address(GG_SPRITE_TABLE + slot);
    gg_vdp_write_byte(y);
    gg_vdp_set_write_address(GG_SPRITE_TABLE + 128 + (slot << 1));
    gg_vdp_write_byte(x);
    gg_vdp_write_byte(pattern);
}

void gg_sprite_end(unsigned char n) {
    unsigned int slot;
    slot = n & 63;
    gg_vdp_set_write_address(GG_SPRITE_TABLE + slot);
    gg_vdp_write_byte(GG_SPRITE_END_Y);
}

unsigned char gg_vdp_status() { return gg_vdp_in_ctrl(); }

void gg_vdp_wait_vblank() {
    while ((gg_vdp_in_ctrl() & GG_STATUS_VBLANK) == 0) {
    }
}

void gg_wait_frames(unsigned int frames) {
    while (frames > 0) {
        gg_vdp_wait_vblank();
        frames = frames - 1;
    }
}

unsigned char gg_vdp_vcount() {
    asm {
        in a, [126]  ; $7E - V counter
        ld [g_rt_a], a
    }
    return rt_a;
}

unsigned char gg_vdp_hcount() {
    asm {
        in a, [127]  ; $7F - H counter
        ld [g_rt_a], a
    }
    return rt_a;
}

unsigned char gg_in_ctrl_a() {
    asm {
        in a, [220]  ; $DC - controller port A
        ld [g_rt_a], a
    }
    return rt_a;
}

unsigned char gg_in_ctrl_b() {
    asm {
        in a, [221]  ; $DD - controller port B
        ld [g_rt_a], a
    }
    return rt_a;
}

unsigned char gg_in_start() {
    asm {
        in a, [0]  ; $00 - Start button/region port
        ld [g_rt_a], a
    }
    return rt_a;
}

unsigned char gg_read_buttons() {
    unsigned char pressed;
    pressed = (gg_in_ctrl_a() ^ 255) & 63;
    if ((gg_in_start() & 128) == 0) pressed = pressed | GG_START;
    return pressed;
}

unsigned char gg_is_japanese() { return (gg_in_start() & 64) == 0; }

void gg_out_sound(unsigned char value) {
    rt_a = value;
    asm {
        ld a, [g_rt_a]
        out [127], a  ; $7F - SN76489 write port
    }
}

void gg_sound_tone(unsigned char channel, unsigned int period) {
    gg_out_sound(128 | ((channel & 3) << 5) | (period & 15));
    gg_out_sound((period >> 4) & 63);
}

unsigned int gg_sound_period(unsigned int hz) {
    unsigned long clock;
    unsigned long divisor;
    unsigned long period;
    if (hz == 0) return 1023;
    clock = 3579545;
    divisor = hz;
    period = clock / (divisor * 32);
    if (period > 1023) return 1023;
    return period;
}

void gg_sound_volume(unsigned char channel, unsigned char attenuation) {
    gg_out_sound(144 | ((channel & 3) << 5) | (attenuation & 15));
}

void gg_sound_noise(unsigned char type, unsigned char rate) { gg_out_sound(224 | (type & 4) | (rate & 3)); }

void gg_sound_off() {
    gg_sound_volume(0, 15);
    gg_sound_volume(1, 15);
    gg_sound_volume(2, 15);
    gg_sound_volume(3, 15);
}

void gg_sound_stereo(unsigned char mask) {
    rt_a = mask;
    asm {
        ld a, [g_rt_a]
        out [6], a  ; $06 - Game Gear stereo register
    }
}
