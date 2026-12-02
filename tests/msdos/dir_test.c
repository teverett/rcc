#include "msdos.h"
#include "results.h"

char buf[64];

void make(char *name, int size) {
    int h;
    h = dos_create(name, 0);
    dos_write(h, size);
    dos_close(h);
}

int main() {
    int count;
    int seenA;
    int sizeOk;
    check(dos_get_drive() == 2);
    check(dos_set_drive(2) >= 3);
    check(dos_get_drive() == 2);
    check(dos_disk_free(0) == 0);
    check(dos_disk_bytes_per_sector() == 512 && dos_disk_sectors_per_cluster() > 0);
    check(dos_disk_total_clusters() > 0 && dos_disk_free_clusters() <= dos_disk_total_clusters());
    check(dos_disk_free(25) == -15);
    dos_disk_reset();
    check(dos_getcwd(0, &buf[0]) == 0 && buf[0] == 0);
    check(dos_mkdir("TDIR") == 0);
    check(dos_mkdir("TDIR") < 0);
    check(dos_chdir("TDIR") == 0);
    check(dos_getcwd(0, &buf[0]) == 0 && streq(&buf[0], "TDIR"));
    check(dos_getcwd(3, &buf[0]) == 0 && streq(&buf[0], "TDIR"));
    check(dos_chdir("NOPE") == -3);
    make("A.FND", 5);
    make("B.FND", 7);
    make("C.OTH", 1);
    check(dos_find_first("*.FND", 0) == 0);
    count = 0;
    seenA = 0;
    sizeOk = 1;
    while (count < 10) {
        count = count + 1;
        dos_find_name(&buf[0]);
        if (streq(&buf[0], "A.FND")) {
            seenA = 1;
            if (dos_find_size() != 5L) sizeOk = 0;
        } else if (streq(&buf[0], "B.FND")) {
            if (dos_find_size() != 7L) sizeOk = 0;
        } else {
            sizeOk = 0;
        }
        if (dos_find_next() != 0) break;
    }
    check(count == 2 && seenA);
    check(sizeOk);
    check(dos_find_next() == -18);
    check(dos_find_first("*.NONE", 0) < 0);
    check(dos_find_first("A.FND", 0) == 0 && (dos_find_attr() & DOS_ATTR_DIRECTORY) == 0
          && dos_find_date() != 0);
    check(dos_cmdline_len() == 0);
    dos_delete("A.FND");
    dos_delete("B.FND");
    dos_delete("C.OTH");
    check(dos_chdir("..") == 0);
    check(dos_find_first("TDIR", DOS_ATTR_DIRECTORY) == 0 && (dos_find_attr() & DOS_ATTR_DIRECTORY) != 0);
    check(dos_find_first("TDIR", 0) < 0);
    check(dos_rmdir("TDIR") == 0);
    check(dos_rmdir("TDIR") < 0);
    finish();
    return 0;
}
