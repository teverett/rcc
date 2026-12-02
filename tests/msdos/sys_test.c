#include "msdos.h"
#include "results.h"

char buf[64];
char far_in[8];
char far_out[8];

int main() {
    unsigned int seg;
    unsigned int seg2;
    unsigned int oldSeg;
    unsigned int oldOff;
    int y;
    check(dos_cmdline_len() == 12);
    check(dos_cmdline_char(0) == ' ' && dos_cmdline_char(1) == 'H' && dos_cmdline_char(11) == 'D');
    check(dos_version_major() >= 2);
    check(dos_version_minor() < 100);
    dos_set_break(1);
    check(dos_get_break() == 1);
    dos_set_break(0);
    check(dos_get_break() == 0);
    dos_set_verify(1);
    check(dos_get_verify() == 1);
    dos_set_verify(0);
    check(dos_get_verify() == 0);
    y = dos_date_year();
    check(y >= 1980 && y <= 2099 && dos_date_month() >= 1 && dos_date_month() <= 12);
    check(dos_date_day() >= 1 && dos_date_day() <= 31 && dos_date_weekday() <= 6);
    check(dos_time_hour() <= 23 && dos_time_minute() <= 59 && dos_time_second() <= 59
          && dos_time_hundredths() <= 99);
    check(dos_set_date(2001, 2, 3) == 0);
    check(dos_date_year() == 2001 && dos_date_month() == 2 && dos_date_day() == 3
          && dos_date_weekday() == 6);
    check(dos_set_date(2001, 13, 1) == -1);
    check(dos_set_time(12, 34, 56, 0) == 0 && dos_time_hour() == 12 && dos_time_minute() == 34);
    check(dos_set_time(25, 0, 0, 0) == -1);
    check(dos_far_peek(dos_cs(), 0x80) == dos_cmdline_len() && dos_far_peekw(dos_cs(), 0x2C) == dos_env_segment());
    check(dos_far_peekw(dos_cs(), 0) == 0x20CD);
    dos_get_vector(0x21);
    check(dos_vector_segment() != 0 || dos_vector_offset() != 0);
    check(dos_far_peekw(0, 0x84) == dos_vector_offset() && dos_far_peekw(0, 0x86) == dos_vector_segment());
    dos_get_vector(0x66);
    oldSeg = dos_vector_segment();
    oldOff = dos_vector_offset();
    dos_set_vector(0x66, 0x1234, 0x5678);
    dos_get_vector(0x66);
    check(dos_vector_segment() == 0x1234 && dos_vector_offset() == 0x5678);
    dos_set_vector(0x66, oldSeg, oldOff);
    dos_get_vector(0x66);
    check(dos_vector_segment() == oldSeg && dos_vector_offset() == oldOff);
    check(dos_shrink_program() == 0);
    seg = dos_alloc(16);
    check(seg != 0 && dos_mem_error() == 0);
    dos_far_poke(seg, 3, 0xA5);
    dos_far_pokew(seg, 4, 0xBEEF);
    check(dos_far_peek(seg, 3) == 0xA5 && dos_far_peekw(seg, 4) == 0xBEEF && dos_far_peek(seg, 5) == 0xBE);
    far_in[0] = 'r';
    far_in[1] = 'c';
    far_in[2] = 'c';
    far_in[3] = 0;
    dos_far_write(seg, 8, &far_in[0], 4);
    dos_far_read(&far_out[0], seg, 8, 4);
    check(streq(&far_out[0], "rcc") && dos_far_peek(seg, 9) == 'c');
    check(dos_resize(seg, 32) == 0);
    seg2 = dos_alloc(0xFFFF);
    check(seg2 == 0 && dos_mem_error() == 8 && dos_mem_largest() > 0);
    check(dos_resize(seg, 0xFFFF) == -8 && dos_mem_largest() >= 32);
    check(dos_free(seg) == 0);
    check(dos_free(dos_cs() + 1) == -9);
    check(dos_env_segment() != 0);
    check(dos_getenv("RCCTEST", &buf[0], 63) == 5 && streq(&buf[0], "HELLO"));
    check(dos_getenv("RCCTES", &buf[0], 63) == -1);
    check(dos_getenv("NOPE_XYZ", &buf[0], 63) == -1);
    check(dos_getenv("RCCTEST", &buf[0], 3) == 3 && streq(&buf[0], "HEL"));
    check(dos_exec("CHILD.COM", "AB") == 0);
    check(dos_exec_exit_code() == 'B' && dos_exec_exit_type() == 0);
    check(dos_exec("CHILD.COM", "") == 0 && dos_exec_exit_code() == 1);
    check(dos_exec("NOPE.COM", "AB") == -2);
    check(dos_getenv("RCCTEST", &buf[0], 63) == 5);
    finish();
    return 0;
}
