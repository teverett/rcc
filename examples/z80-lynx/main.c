#include "../../src/rt/lynx/lynx.h"

int main() {
    lynx_crtc_write_reg(14, 0);
    lynx_crtc_write_reg(15, 0);
    lynx_sound_write(159);
    return 0;
}
