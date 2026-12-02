#include "bbc.h"

int bbc_osbyte_xy(unsigned char a, unsigned char x, unsigned char y) {
    int lo;
    lo = bbc_osbyte(a, x, y);
    return lo | (bbc_osbyte_y() << 8);
}

unsigned char bbc_os_version() {
    return bbc_osbyte(0, 1, 0);
}

void bbc_select_input(unsigned char n) {
    bbc_osbyte(2, n, 0);
}

void bbc_select_output(unsigned char n) {
    bbc_osbyte(3, n, 0);
}

void bbc_cursor_editing(unsigned char mode) {
    bbc_osbyte(4, mode, 0);
}

void bbc_adc_channels(unsigned char n) {
    bbc_osbyte(16, n, 0);
}

void bbc_adc_start(unsigned char channel) {
    bbc_osbyte(17, channel, 0);
}

unsigned char bbc_vdu_status() {
    return bbc_osbyte(117, 0, 0);
}

void bbc_close_spool_exec() {
    bbc_osbyte(119, 0, 0);
}

unsigned char bbc_key_scan(unsigned char from) {
    return bbc_osbyte(121, from, 0);
}

int bbc_adval(unsigned char channel) {
    return bbc_osbyte_xy(128, channel, 0);
}

unsigned char bbc_adval_buttons() {
    return bbc_osbyte(128, 0, 0) & 3;
}

unsigned char bbc_adval_last_channel() {
    bbc_osbyte(128, 0, 0);
    return bbc_osbyte_y();
}

unsigned char bbc_buffer_count(unsigned char buf) {
    return bbc_osbyte(128, 255 - buf, 0);
}

int bbc_inkey(int centiseconds) {
    unsigned char key;
    key = bbc_osbyte(129, centiseconds & 255, (centiseconds >> 8) & 127);
    if (bbc_osbyte_y() == 0) return key;
    if (bbc_osbyte_y() == 27) return BBC_INKEY_ESCAPE;
    return BBC_INKEY_TIMEOUT;
}

unsigned char bbc_key_pressed(int inkey) {
    return bbc_osbyte(129, inkey & 255, 255) == 255;
}

unsigned char bbc_shift_pressed() {
    return bbc_key_pressed(-1);
}

unsigned char bbc_ctrl_pressed() {
    return bbc_key_pressed(-2);
}

int bbc_oshwm() {
    return bbc_osbyte_xy(131, 0, 0);
}

int bbc_himem() {
    return bbc_osbyte_xy(132, 0, 0);
}

int bbc_mode_himem(unsigned char mode) {
    return bbc_osbyte_xy(133, mode, 0);
}

unsigned char bbc_pos() {
    return bbc_osbyte(134, 0, 0);
}

unsigned char bbc_vpos() {
    bbc_osbyte(134, 0, 0);
    return bbc_osbyte_y();
}

unsigned char bbc_char_at_cursor() {
    return bbc_osbyte(135, 0, 0);
}

unsigned char bbc_screen_mode() {
    bbc_osbyte(135, 0, 0);
    return bbc_osbyte_y();
}

void bbc_buffer_insert(unsigned char buf, unsigned char c) {
    bbc_osbyte(138, buf, c);
}

int bbc_buffer_remove(unsigned char buf) {
    bbc_osbyte(145, buf, 0);
    if (bbc_osbyte_carry()) return -1;
    return bbc_osbyte_y();
}

unsigned char bbc_fred_read(unsigned char offset) {
    bbc_osbyte(146, offset, 0);
    return bbc_osbyte_y();
}

void bbc_fred_write(unsigned char offset, unsigned char value) {
    bbc_osbyte(147, offset, value);
}

unsigned char bbc_jim_read(unsigned char offset) {
    bbc_osbyte(148, offset, 0);
    return bbc_osbyte_y();
}

void bbc_jim_write(unsigned char offset, unsigned char value) {
    bbc_osbyte(149, offset, value);
}

unsigned char bbc_sheila_read(unsigned char offset) {
    bbc_osbyte(150, offset, 0);
    return bbc_osbyte_y();
}

void bbc_sheila_write(unsigned char offset, unsigned char value) {
    bbc_osbyte(151, offset, value);
}

void bbc_sound_enable(unsigned char on) {
    bbc_osbyte(210, on == 0, 0);
}
