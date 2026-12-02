// EXPECT: 0
// DUMP: 0x01F0:8 = 0000 00A5 0000 0000 0000 0001 0000 0000
// DUMP: 0x01FB:3 = 0000 000C 003F
#include "../../src/rt/intv/intv.h"

int main() {
    intv_psg_tone(1, 0x01A5);
    intv_psg_volume(1, 12);
    intv_psg_volume(2, INTV_PSG_VOLUME_ENVELOPE);
    if (intv_psg_read(INTV_PSG_TONE_A_LO + 1) != 0xA5u) return 1;
    if (intv_psg_read(INTV_PSG_VOLUME_A + 2) != 0x3Fu) return 2;
    return 0;
}
