// Calls every src/rt/dragon64/dragon64.h function, so linking it against all six library
// objects checks that every declared symbol resolves.
#include "../../src/rt/dragon64/dragon64.h"

unsigned char buf[255];

int main() {
    int row;
    dragon64_cls();
    dragon64_putc(0, 0, 'A');
    dragon64_putraw(0, 1, dragon64_getraw(0, 0));
    dragon64_puts(1, 0, "ROW ONE");
    dragon64_gotoxy(2, 0);
    dragon64_putchar('X');
    dragon64_print("REST OF LINE");
    row = 0;
    while (row < DRAGON64_ROWS + 1) {
        dragon64_putchar(10);
        row = row + 1;
    }
    dragon64_scroll();
    dragon64_newline();
    dragon64_set(0, 0, 3);
    dragon64_reset(0, 0);
    row = dragon64_point(1, 1);

    row = dragon64_kbd_column(0) + dragon64_key_down(2, 1) + dragon64_any_key() + dragon64_inkey();
    if (row == 1000) row = dragon64_getkey();
    row = dragon64_joystick(0) + dragon64_button(0);

    dragon64_sound_on();
    dragon64_dac(32);
    dragon64_tone(10, 2, 40);
    dragon64_sound_off();

    dragon64_video_base(DRAGON64_GFX_PAGE);
    dragon64_video_mode(DRAGON64_MODE_RG6, 0);
    dragon64_gfx_cls(0);
    dragon64_gfx_pset(1, 1, 1);
    row = dragon64_gfx_point(1, 1) + dragon64_gfx_width() + dragon64_gfx_height() + dragon64_get_mode();
    dragon64_video_mode(DRAGON64_MODE_TEXT, 0);
    dragon64_video_base(DRAGON64_VIDEO_BASE);

    if (!dragon64_printer_busy()) dragon64_printer_putc('P');
    dragon64_printer_print("OK");
    dragon64_motor_on();
    dragon64_motor_off();
    dragon64_cas_write_start();
    dragon64_cas_write_block(DRAGON64_BLOCK_DATA, &buf[0], 0);
    dragon64_cas_stop();
    dragon64_cas_read_start();
    row = dragon64_cas_read_block(&buf[0]) + dragon64_cas_block_type() + dragon64_cas_block_length();
    dragon64_cas_stop();
    dragon64_set_timer(0);
    row = row + dragon64_basic_64k();

    dragon64_serial_init(DRAGON64_BAUD_1200);
    dragon64_serial_set_baud(DRAGON64_BAUD_9600);
    row = row + dragon64_serial_status() + dragon64_serial_rx_ready() + dragon64_serial_tx_ready();
    dragon64_serial_putc('S');
    dragon64_serial_print("OK");
    row = row + dragon64_serial_poll();
    if (row == 1000) row = dragon64_serial_getc();
    return dragon64_timer() + row;
}
