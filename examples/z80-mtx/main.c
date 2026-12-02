#include "../../src/rt/mtx/mtx.h"

int main() {
    mtx_vdp_set_write_address(0);
    mtx_vdp_write_byte(1);
    mtx_vdp_write_byte(2);
    mtx_vdp_write_byte(3);
    mtx_vdp_write_byte(4);
    mtx_out_sound(159);
    return 0;
}
