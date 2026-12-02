// EXPECT: 0
// DUMP: 0x01F3:1 = 0034
// DUMP: 0x01F7:4 = 0012 003F 0011 000E
// DUMP: 0x01FB:3 = 0000 0000 0000
#include "../../src/rt/intv/intv.h"

int main() {
    intv_psg_volume(0, 9);
    intv_psg_envelope(0x1234, INTV_PSG_ENV_CONTINUE | INTV_PSG_ENV_ATTACK | INTV_PSG_ENV_ALTERNATE);
    intv_psg_noise(0x31);
    intv_psg_mixer(0xFF);
    if (intv_psg_read(INTV_PSG_MIXER) != 0x3Fu) return 1;
    intv_psg_mixer(INTV_PSG_TONE_A_OFF | INTV_PSG_NOISE_C_OFF);
    if (intv_psg_read(INTV_PSG_MIXER) != 0x21u) return 2;
    intv_psg_silence();
    return 0;
}
