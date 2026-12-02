#include "msdos.h"
#include "results.h"

int main() {
    int h;
    int h2;
    int i;
    int ok;
    dos_delete("F1.DAT");
    dos_delete("F2.DAT");
    h = dos_create("F1.DAT", 0);
    check(h >= 5);
    i = 0;
    while (i < 10) {
        dos_buf_set(i, 'a' + i);
        i = i + 1;
    }
    check(dos_write(h, 10) == 10);
    check(dos_seek(h, 0, 2) == 10);
    check(dos_seek_long(h, 0L, 2) == 10L);
    check(dos_seek_long(h, 3L, 0) == 3L);
    check(dos_seek_long(h, 70000L, 0) == 70000L);
    check(dos_seek_long(h, -2L, 1) == 69998L);
    check(dos_ioctl_get_info(h) == 0 && (dos_ioctl_info() & 0x80) == 0);
    check(dos_ioctl_get_info(1) == 0 && (dos_ioctl_info() & 0x80) != 0);
    check(dos_ioctl_get_info(99) < 0);
    h2 = dos_dup(h);
    check(h2 >= 5 && h2 != h);
    check(dos_seek(h2, 4, 0) == 4 && dos_seek(h, 0, 1) == 4);
    check(dos_close(h2) == 0);
    check(dos_dup(99) < 0);
    h2 = dos_open("NUL", 1);
    check(dos_dup2(h, h2) == 0 && dos_seek(h2, 6, 0) == 6 && dos_seek(h, 0, 1) == 6);
    dos_close(h2);
    check(dos_set_ftime(h, 0x6000, 0x2A43) == 0);
    check(dos_close(h) == 0);
    h = dos_open("F1.DAT", 0);
    check(h >= 5);
    check(dos_get_ftime(h) == 0 && dos_ftime_time() == 0x6000 && dos_ftime_date() == 0x2A43);
    check(dos_get_ftime(99) < 0);
    check(dos_read(h, 255) == 10 && dos_buf_get(0) == 'a' && dos_buf_get(9) == 'j');
    check(dos_read(h, 255) == 0);
    check(dos_seek(h, 2, 0) == 2 && dos_read(h, 1) == 1 && dos_buf_get(0) == 'c');
    dos_close(h);
    check(dos_close(h) < 0);
    check(dos_get_attr("F1.DAT") >= 0 && (dos_get_attr("F1.DAT") & DOS_ATTR_READONLY) == 0);
    check(dos_set_attr("F1.DAT", DOS_ATTR_READONLY) == 0);
    check((dos_get_attr("F1.DAT") & DOS_ATTR_READONLY) != 0);
    check(dos_open("F1.DAT", 1) < 0);
    check(dos_set_attr("F1.DAT", 0) == 0 && (dos_get_attr("F1.DAT") & DOS_ATTR_READONLY) == 0);
    check(dos_get_attr("NOPE.DAT") == -2);
    check(dos_rename("F1.DAT", "F2.DAT") == 0);
    check(dos_open("F1.DAT", 0) == -2);
    check(dos_rename("F1.DAT", "F3.DAT") < 0);
    check(dos_delete("F2.DAT") == 0);
    check(dos_delete("F2.DAT") == -2);
    check(dos_open("NOPE.DAT", 0) == -2);
    finish();
    return 0;
}
