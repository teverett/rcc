#include "../../src/rt/sordm5/sordm5.h"

int main() {
    sordm5_vdp_set_write_address(0);
    sordm5_vdp_write_byte(1);
    sordm5_vdp_write_byte(2);
    sordm5_vdp_write_byte(3);
    sordm5_vdp_write_byte(4);
    sordm5_out_sound(159);
    return 0;
}
