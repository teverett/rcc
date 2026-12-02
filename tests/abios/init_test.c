#include "msdos.h"
#include "abios.h"
#include "mock_abios.h"

extern int abios_anchor_segment;
extern int abios_cda_skew;
extern unsigned char abios_cda_raw[506];
unsigned int abios_cda_get(int off);

// Initialization Table used below, with the Logical IDs abios_init() must assign:
//   0: Internal Calls  LID 2
//   1: Video           LID 3
//   2: Async, 2 LIDs   LIDs 4-5
//   3: RTC             LID 6, its init routine fails
//   4: Video patch     LID 7, no Device Block or Function Transfer Table
//   5: NVRAM           LID 8
//   6: Keyboard Sec.   LID 9, Request Block longer than the library's 256 bytes
int main() {
    unsigned int cdaLinear;
    unsigned int rc;
    int calls;

    mock_entry(ABIOS_DEV_INTERNAL, 1, 0x20, 0x20, 0x10, 18);
    mock_entry(ABIOS_DEV_VIDEO, 1, 0x30, 0x40, 0x60, 0);
    mock_entry(ABIOS_DEV_ASYNC, 2, 0x40, 0x50, 0x80, 0);
    mock_entry(ABIOS_DEV_RTC, 1, 0x20, 0x20, 0x40, 0);
    mock_entry(ABIOS_DEV_VIDEO, 1, 0, 0x40, 0, 0);
    mock_entry(ABIOS_DEV_NVRAM, 1, 0x20, 0x30, 0x40, 0);
    mock_entry(ABIOS_DEV_KBD_SECURITY, 1, 0x20, 0x200, 0x40, 0);
    mock_fail_lid = 6;
    mock_install();

    mock_check(abios_init() == ABIOS_INIT_OK);
    // The RAM extension area passed in DS is a terminator header: AA55h, length 0.
    mock_check(mock_ramext[0] == 0xAA55u && (mock_ramext[1] & 255) == 0);
    mock_check(mock_init_calls == 7);
    mock_check(mock_init_dx[2] == 4 && mock_init_cx[2] == 2);
    mock_check(mock_init_dx[6] == 9 && mock_init_cx[6] == 1);
    mock_check(mock_init_ds[0] == abios_anchor_segment && mock_init_ds[5] == abios_anchor_segment);
    // The anchor segment's offset 0 is the Common Data Area's first byte.
    cdaLinear = (unsigned int)&abios_cda_raw[abios_cda_skew];
    mock_check((abios_anchor_segment - mock_cs()) * 16 == cdaLinear && (cdaLinear & 15) == 0);
    mock_check(abios_cda_get(0) == 482 && abios_cda_get(2) == 48 && abios_cda_get(488) == 2);
    // Data pointers converted from physical addresses: 400h -> 0040:0000, E0000h -> E000:0000.
    mock_check(abios_cda_get(484) == 0 && abios_cda_get(486) == 0x40 && abios_cda_get(482) == 0x100);
    mock_check(abios_cda_get(478) == 0 && abios_cda_get(480) == 0xE000);
    mock_check(abios_lid(ABIOS_DEV_INTERNAL, 0) == 2 && abios_lid(ABIOS_DEV_VIDEO, 0) == 3);
    mock_check(abios_lid(ABIOS_DEV_ASYNC, 0) == 4 && abios_lid(ABIOS_DEV_ASYNC, 1) == 5
               && abios_lid(ABIOS_DEV_ASYNC, 2) == -1);
    mock_check(abios_lid(ABIOS_DEV_RTC, 0) == -1 && abios_lid(ABIOS_DEV_VIDEO, 1) == -1);
    mock_check(abios_lid(ABIOS_DEV_NVRAM, 0) == 8 && abios_lid_rb_length(8) == 0x30);
    // A failed init routine leaves its Logical ID as a null Common Data Area entry, and a
    // patch entry's zero-length Device Block / Function Transfer Table are 0:0.
    mock_check(abios_cda_get(48) == 0 && abios_cda_get(50) == 0 && abios_cda_get(52) == 0 && abios_cda_get(54) == 0);
    mock_check(abios_cda_get(56) == 0 && abios_cda_get(58) == 0 && abios_cda_get(60) == 0 && abios_cda_get(62) == 0);
    // Logical ID k's pointers sit at 8*k: Async's two LIDs share one Function Transfer
    // Table and have separate Device Blocks.
    mock_check(abios_cda_get(36) == abios_cda_get(44) && abios_cda_get(32) != abios_cda_get(40)
               && abios_cda_get(34) == mock_cs());

    // Return Logical ID Parameters reaches the Device Block the Common Data Area names.
    mock_reply_word(0x12, ABIOS_DEV_VIDEO);
    mock_reply_word(0x14, 1);
    mock_reply_word(0x16, 3);
    mock_reply_word(0x18, 0x40);
    mock_reply_word(0x1A, 0x0201);
    mock_reply[0] = 0xFF;
    mock_reply[1] = 0xFF;
    mock_rc = 0;
    rc = abios_ping_video();
    mock_check(rc == ABIOS_RC_OK && mock_db_lid == 3 && mock_anchor == abios_anchor_segment);
    mock_check(mock_seen_word(0) == 0x20 && mock_seen_word(2) == 3 && mock_seen_word(6) == 1
               && mock_seen_word(0x0C) == 0xFFFF);
    mock_check(abios_ping_device_id() == 3 && abios_ping_unit_count() == 1 && abios_ping_flags() == 3
               && abios_ping_rb_length() == 0x40 && abios_ping_secondary_device_id() == 1
               && abios_ping_revision() == 2 && abios_ping_interrupt_level() == 0xFF);
    // Reserved input fields are zero even after an earlier reply wrote there.
    rc = abios_ping(4);
    mock_check(mock_db_lid == 4 && mock_seen_word(0x1A) == 0 && mock_seen_word(0x1C) == 0 && mock_seen_word(0x1E) == 0);
    // Error Return Codes keep all 16 bits.
    mock_rc = 0x9100;
    rc = abios_ping(5);
    mock_check(rc == 0x9100 && mock_db_lid == 5);

    calls = mock_start_calls;
    mock_check(abios_ping(6) == ABIOS_RC_INVALID_LID && abios_ping(7) == ABIOS_RC_INVALID_LID
               && abios_ping(49) == ABIOS_RC_INVALID_LID && mock_start_calls == calls);
    mock_check(abios_kbdsec_enable() == ABIOS_RC_INVALID_RB_LENGTH && abios_rtc_cancel_alarm() == ABIOS_RC_INVALID_LID
               && mock_start_calls == calls);
    mock_check(abios_keyboard_available() == 0 && abios_video_available() == 1);

    mock_finish();
    return 0;
}
