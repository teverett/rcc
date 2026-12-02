// Calls every src/rt/dragon32/dragon32.h function, so linking it against all five library
// objects checks that every declared symbol resolves.
#include "../../src/rt/dragon32/dragon32.h"

unsigned char buf[255];

int main() {
    int row;
    dragon32_cls();
    dragon32_putc(0, 0, 'A');
    dragon32_putraw(0, 1, dragon32_getraw(0, 0));
    dragon32_puts(1, 0, "ROW ONE");
    dragon32_gotoxy(2, 0);
    dragon32_putchar('X');
    dragon32_print("REST OF LINE");
    row = 0;
    while (row < DRAGON32_ROWS + 1) {
        dragon32_putchar(10);
        row = row + 1;
    }
    dragon32_scroll();
    dragon32_newline();
    dragon32_set(0, 0, 3);
    dragon32_reset(0, 0);
    row = dragon32_point(1, 1);

    row = dragon32_kbd_column(0) + dragon32_key_down(2, 1) + dragon32_any_key() + dragon32_inkey();
    if (row == 1000) row = dragon32_getkey();
    row = dragon32_joystick(0) + dragon32_button(0);

    dragon32_sound_on();
    dragon32_dac(32);
    dragon32_tone(10, 2, 40);
    dragon32_sound_off();

    dragon32_video_base(DRAGON32_GFX_PAGE);
    dragon32_video_mode(DRAGON32_MODE_RG6, 0);
    dragon32_gfx_cls(0);
    dragon32_gfx_pset(1, 1, 1);
    row = dragon32_gfx_point(1, 1) + dragon32_gfx_width() + dragon32_gfx_height() + dragon32_get_mode();
    dragon32_video_mode(DRAGON32_MODE_TEXT, 0);
    dragon32_video_base(DRAGON32_VIDEO_BASE);

    if (!dragon32_printer_busy()) dragon32_printer_putc('P');
    dragon32_printer_print("OK");
    dragon32_motor_on();
    dragon32_motor_off();
    dragon32_cas_write_start();
    dragon32_cas_write_block(DRAGON32_BLOCK_DATA, &buf[0], 0);
    dragon32_cas_stop();
    dragon32_cas_read_start();
    row = dragon32_cas_read_block(&buf[0]) + dragon32_cas_block_type() + dragon32_cas_block_length();
    dragon32_cas_stop();
    dragon32_set_timer(0);
    return dragon32_timer() + row;
}
