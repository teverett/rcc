#include "sms.h"

unsigned char rt_a;
unsigned char sms_regs[11];
unsigned char sms_pause_seen;
// Incremented by the entry sequence's NMI handler on every Pause press (Z80SegaEntry.h).
extern unsigned char sega_pause_count;

void sms_vdp_write_byte(unsigned char value) {
    rt_a = value;
    asm {
        ld a, [g_rt_a]
        out [190], a  ; VDP data port, $BE
    }
}

unsigned char sms_vdp_read_byte() {
    asm {
        in a, [190]  ; VDP data port, $BE
        ld [g_rt_a], a
    }
    return rt_a;
}

void sms_vdp_out_ctrl(unsigned char value) {
    rt_a = value;
    asm {
        ld a, [g_rt_a]
        out [191], a  ; VDP control/status port, $BF
    }
}

unsigned char sms_vdp_in_ctrl() {
    asm {
        in a, [191]  ; VDP control/status port, $BF
        ld [g_rt_a], a
    }
    return rt_a;
}

void sms_vdp_write_reg(unsigned char reg, unsigned char value) {
    if (reg < 11) sms_regs[reg] = value;
    sms_vdp_out_ctrl(value);
    sms_vdp_out_ctrl(reg | 128);
}

unsigned char sms_vdp_reg(unsigned char reg) {
    if (reg < 11) return sms_regs[reg];
    return 0;
}

void sms_vdp_set_write_address(unsigned int addr) {
    sms_vdp_out_ctrl(addr & 255);
    sms_vdp_out_ctrl(((addr >> 8) & 63) | 64);
}

void sms_vdp_set_read_address(unsigned int addr) {
    sms_vdp_out_ctrl(addr & 255);
    sms_vdp_out_ctrl((addr >> 8) & 63);
}

void sms_vdp_set_cram_address(unsigned char index) {
    sms_vdp_out_ctrl(index & 31);
    sms_vdp_out_ctrl(192);
}

void sms_vdp_write(unsigned int addr, unsigned char *data, unsigned int count) {
    unsigned int i;
    sms_vdp_set_write_address(addr);
    i = 0;
    while (i < count) {
        sms_vdp_write_byte(data[i]);
        i = i + 1;
    }
}

void sms_vdp_fill(unsigned int addr, unsigned char value, unsigned int count) {
    unsigned int i;
    sms_vdp_set_write_address(addr);
    i = 0;
    while (i < count) {
        sms_vdp_write_byte(value);
        i = i + 1;
    }
}

void sms_vdp_init() {
    unsigned char i;
    sms_vdp_write_reg(1, 0);      // display off while VRAM is cleared
    sms_vdp_write_reg(0, 4);      // Mode 4
    sms_vdp_write_reg(2, 255);    // name table at $3800
    sms_vdp_write_reg(3, 255);
    sms_vdp_write_reg(4, 255);
    sms_vdp_write_reg(5, 255);    // sprite attribute table at $3F00
    sms_vdp_write_reg(6, 251);    // sprite patterns at $0000
    sms_vdp_write_reg(7, 0);
    sms_vdp_write_reg(8, 0);
    sms_vdp_write_reg(9, 0);
    sms_vdp_write_reg(10, 255);
    sms_vdp_fill(0, 0, 16384);
    sms_vdp_set_cram_address(0);
    i = 0;
    while (i < 32) {
        sms_vdp_write_byte(0);
        i = i + 1;
    }
    sms_sprite_end(0);
    sms_vdp_display(1);
}

void sms_vdp_display(unsigned char on) {
    if (on) {
        sms_vdp_write_reg(1, sms_regs[1] | 64);
    } else {
        sms_vdp_write_reg(1, sms_regs[1] & 191);
    }
}

void sms_vdp_sprite_size(unsigned char tall, unsigned char zoom) {
    unsigned char flags;
    flags = sms_regs[1] & 252;
    if (tall) flags = flags | 2;
    if (zoom) flags = flags | 1;
    sms_vdp_write_reg(1, flags);
}

void sms_vdp_set_scroll(unsigned char x, unsigned char y) {
    sms_vdp_write_reg(8, x);
    sms_vdp_write_reg(9, y);
}

void sms_vdp_blank_left_column(unsigned char on) {
    if (on) {
        sms_vdp_write_reg(0, sms_regs[0] | 32);
    } else {
        sms_vdp_write_reg(0, sms_regs[0] & 223);
    }
}

void sms_vdp_set_backdrop(unsigned char index) { sms_vdp_write_reg(7, index & 15); }

unsigned char sms_rgb(unsigned char r, unsigned char g, unsigned char b) {
    return ((b & 3) << 4) | ((g & 3) << 2) | (r & 3);
}

void sms_vdp_set_color(unsigned char index, unsigned char color) {
    sms_vdp_set_cram_address(index);
    sms_vdp_write_byte(color & 63);
}

void sms_vdp_set_tile_pattern(unsigned int tile, unsigned char *rows) {
    sms_vdp_write(SMS_PATTERN_BASE + ((tile & 511) << 5), rows, 32);
}

void sms_vdp_set_tile(unsigned char col, unsigned char row, unsigned int entry) {
    unsigned int offset;
    offset = row;
    offset = (offset << 5) + (col & 31);
    sms_vdp_set_write_address(SMS_NAME_TABLE + (offset << 1));
    sms_vdp_write_byte(entry & 255);
    sms_vdp_write_byte((entry >> 8) & 31);
}

void sms_sprite_set(unsigned char n, unsigned char x, unsigned char y, unsigned char pattern) {
    unsigned int slot;
    slot = n & 63;
    sms_vdp_set_write_address(SMS_SPRITE_TABLE + slot);
    sms_vdp_write_byte(y);
    sms_vdp_set_write_address(SMS_SPRITE_TABLE + 128 + (slot << 1));
    sms_vdp_write_byte(x);
    sms_vdp_write_byte(pattern);
}

void sms_sprite_end(unsigned char n) {
    unsigned int slot;
    slot = n & 63;
    sms_vdp_set_write_address(SMS_SPRITE_TABLE + slot);
    sms_vdp_write_byte(SMS_SPRITE_END_Y);
}

unsigned char sms_vdp_status() { return sms_vdp_in_ctrl(); }

void sms_vdp_wait_vblank() {
    while ((sms_vdp_in_ctrl() & SMS_STATUS_VBLANK) == 0) {
    }
}

void sms_wait_frames(unsigned int frames) {
    while (frames > 0) {
        sms_vdp_wait_vblank();
        frames = frames - 1;
    }
}

unsigned char sms_vdp_vcount() {
    asm {
        in a, [126]  ; $7E - V counter
        ld [g_rt_a], a
    }
    return rt_a;
}

unsigned char sms_vdp_hcount() {
    asm {
        in a, [127]  ; $7F - H counter
        ld [g_rt_a], a
    }
    return rt_a;
}

unsigned char sms_in_ctrl_a() {
    asm {
        in a, [220]  ; $DC - I/O port A/B
        ld [g_rt_a], a
    }
    return rt_a;
}

unsigned char sms_in_ctrl_b() {
    asm {
        in a, [221]  ; $DD - I/O port B/misc
        ld [g_rt_a], a
    }
    return rt_a;
}

unsigned char sms_read_buttons() { return (sms_in_ctrl_a() ^ 255) & 63; }

unsigned char sms_read_buttons2() {
    unsigned char a;
    unsigned char b;
    a = (sms_in_ctrl_a() ^ 255) >> 6;
    b = (sms_in_ctrl_b() ^ 255) & 15;
    return a | (b << 2);
}

unsigned char sms_reset_pressed() { return (sms_in_ctrl_b() & 16) == 0; }

unsigned char sms_pause_pressed() {
    unsigned char count;
    count = sega_pause_count;
    if (count == sms_pause_seen) return 0;
    sms_pause_seen = count;
    return 1;
}

void sms_io_control(unsigned char value) {
    rt_a = value;
    asm {
        ld a, [g_rt_a]
        out [63], a  ; $3F - I/O control port
    }
}

unsigned char sms_is_japanese() {
    unsigned char japanese;
    japanese = 0;
    sms_io_control(245);    // both TH lines output, driven high
    if ((sms_in_ctrl_b() & 192) != 192) japanese = 1;
    sms_io_control(85);     // both TH lines output, driven low
    if ((sms_in_ctrl_b() & 192) != 0) japanese = 1;
    sms_io_control(255);
    return japanese;
}

void sms_out_sound(unsigned char value) {
    rt_a = value;
    asm {
        ld a, [g_rt_a]
        out [127], a  ; $7F - SN76489 write port
    }
}

void sms_sound_tone(unsigned char channel, unsigned int period) {
    sms_out_sound(128 | ((channel & 3) << 5) | (period & 15));
    sms_out_sound((period >> 4) & 63);
}

unsigned int sms_sound_period(unsigned int hz) {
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

void sms_sound_volume(unsigned char channel, unsigned char attenuation) {
    sms_out_sound(144 | ((channel & 3) << 5) | (attenuation & 15));
}

void sms_sound_noise(unsigned char type, unsigned char rate) { sms_out_sound(224 | (type & 4) | (rate & 3)); }

void sms_sound_off() {
    sms_sound_volume(0, 15);
    sms_sound_volume(1, 15);
    sms_sound_volume(2, 15);
    sms_sound_volume(3, 15);
}
