#include "msdos.h"
#include "abios.h"
#include "mock_abios.h"

unsigned char buf[16];

void clear_buf() {
    int i;
    i = 0;
    while (i < 16) {
        buf[i] = 0;
        i = i + 1;
    }
}

int seen_ptr_is_buf(int offset) {
    return mock_seen_word(offset) == (unsigned int)&buf[0] && mock_seen_word(offset + 2) == mock_cs();
}

// One initialized Logical ID per device the typed wrappers use, each with a 0x70-byte
// Request Block: Internal 2, Video 3, RTC 4, System Services 5, NMI 6, NVRAM 7, DMA 8,
// POS 9, Keyboard Security 10.
int main() {
    int a;
    int b;
    int c;
    long la;
    long lb;
    unsigned int lo;
    unsigned int hi;

    mock_entry(ABIOS_DEV_INTERNAL, 1, 0x20, 0x70, 0x10, 18);
    mock_entry(ABIOS_DEV_VIDEO, 1, 0x20, 0x70, 0x40, 0);
    mock_entry(ABIOS_DEV_RTC, 1, 0x20, 0x70, 0x40, 0);
    mock_entry(ABIOS_DEV_SYSTEM, 1, 0x20, 0x70, 0x40, 0);
    mock_entry(ABIOS_DEV_NMI, 1, 0x20, 0x70, 0x40, 0);
    mock_entry(ABIOS_DEV_NVRAM, 1, 0x20, 0x70, 0x40, 0);
    mock_entry(ABIOS_DEV_DMA, 1, 0x20, 0x70, 0x40, 0);
    mock_entry(ABIOS_DEV_POS, 1, 0x20, 0x70, 0x40, 0);
    mock_entry(ABIOS_DEV_KBD_SECURITY, 1, 0x20, 0x70, 0x40, 0);
    mock_install();
    mock_check(abios_init() == ABIOS_INIT_OK);
    mock_rc = 0;

    // Video
    mock_reply_word(0x1E, 0x12);
    mock_reply[0x34 - 16] = 0;
    mock_check(abios_video_read_params() == 0 && mock_seen_word(0) == 0x70 && mock_seen_word(2) == 3
               && mock_seen_word(6) == 3 && abios_rb_word(ABIOS_VIDEO_MODE) == 0x12);
    mock_check(abios_video_set_mode(0x12, 2, 5, 0x0102, 0x0F) == 0 && mock_seen_word(6) == 5
               && mock_seen_word(0x1A) == 5 && mock_rb_seen[0x1C] == 2 && mock_seen_word(0x1E) == 0x12
               && mock_seen_word(0x24) == 0x0102 && mock_seen_word(0x26) == 0x0F && mock_seen_word(0x28) == 0);
    mock_poke_at = 0x12;
    clear_buf();
    mock_check(abios_video_rom_fonts(&buf[0]) == 0 && mock_seen_word(6) == 0x0B && buf[0] == 0x5A
               && seen_ptr_is_buf(0x12));
    clear_buf();
    mock_check(abios_video_save_env(&buf[0], 7) == 0 && mock_seen_word(6) == 0x0C && mock_seen_word(0x2C) == 7
               && buf[0] == 0x5A);
    clear_buf();
    mock_check(abios_video_restore_env(&buf[0], 3, 1) == 0 && mock_seen_word(6) == 0x0D && mock_seen_word(0x2C) == 3
               && mock_seen_word(0x1A) == 1 && buf[0] == 0x5A);
    clear_buf();
    mock_check(abios_video_alpha_load(&buf[0], 16, 0, 14, 2, 65) == 0 && mock_seen_word(6) == 0x0F
               && mock_seen_word(0x18) == 16 && mock_rb_seen[0x1D] == 0 && mock_seen_word(0x22) == 14
               && mock_seen_word(0x24) == 2 && mock_seen_word(0x28) == 65 && buf[0] == 0x5A);
    mock_check(abios_video_enhanced_alpha_load(&buf[0], 0, 3, 16, 1, 0) == 0 && mock_seen_word(6) == 0x10
               && mock_rb_seen[0x1D] == 3 && mock_seen_word(0x22) == 16);
    clear_buf();
    mock_check(abios_video_read_color_block(&buf[0], 4, 5) == 0 && mock_seen_word(6) == 0x15
               && mock_seen_word(0x2A) == 4 && mock_seen_word(0x18) == 5 && buf[0] == 0x5A);
    mock_check(abios_video_write_color_block(&buf[0], 6, 2, 4) == 0 && mock_seen_word(6) == 0x16
               && mock_seen_word(0x2A) == 6 && mock_seen_word(0x18) == 2 && mock_seen_word(0x1A) == 4);
    mock_poke_at = 0;
    mock_check(abios_video_select_char_blocks(0x0301) == 0 && mock_seen_word(6) == 0x0E
               && mock_seen_word(0x24) == 0x0301);
    mock_reply_word(0x34, 0x2A);
    mock_check(abios_video_read_palette(9, &a) == 0 && mock_seen_word(6) == 0x11 && mock_seen_word(0x32) == 9 && a == 0x2A);
    mock_check(abios_video_write_palette(10, 0x15) == 0 && mock_seen_word(6) == 0x12 && mock_seen_word(0x32) == 10
               && mock_seen_word(0x34) == 0x15);
    mock_reply_word(0x2C, 11);
    mock_reply_word(0x2E, 22);
    mock_reply_word(0x30, 33);
    mock_check(abios_video_read_color(200, &a, &b, &c) == 0 && mock_seen_word(6) == 0x13 && mock_seen_word(0x2A) == 200
               && a == 11 && b == 22 && c == 33);
    mock_check(abios_video_write_color(7, 1, 2, 3, 4) == 0 && mock_seen_word(6) == 0x14 && mock_seen_word(0x2A) == 7
               && mock_seen_word(0x2C) == 1 && mock_seen_word(0x2E) == 2 && mock_seen_word(0x30) == 3
               && mock_seen_word(0x1A) == 4);

    // Real-Time Clock
    mock_check(abios_rtc_read_params() == 0 && mock_seen_word(2) == 4 && mock_seen_word(6) == 3);
    mock_check(abios_rtc_set_24_hour(1) == 0 && mock_seen_word(6) == 4 && mock_rb_seen[0x19] == 2);
    mock_check(abios_rtc_cancel_alarm() == 0 && mock_seen_word(6) == 0x0C && abios_rtc_cancel_periodic() == 0
               && mock_seen_word(6) == 0x0E && abios_rtc_cancel_update_ended() == 0 && mock_seen_word(6) == 0x10);
    mock_reply[0x12 - 16] = 0x23;
    mock_reply[0x13 - 16] = 0x59;
    mock_reply[0x14 - 16] = 0x58;
    mock_reply[0x15 - 16] = 0x19;
    mock_reply[0x16 - 16] = 0x88;
    mock_reply[0x17 - 16] = 0x05;
    mock_reply[0x18 - 16] = 0x31;
    clear_buf();
    mock_check(abios_rtc_read_time_date(&buf[0]) == 0 && mock_seen_word(6) == 0x11 && buf[0] == 0x23 && buf[1] == 0x59
               && buf[2] == 0x58 && buf[3] == 0x19 && buf[4] == 0x88 && buf[5] == 0x05 && buf[6] == 0x31);
    buf[0] = 0x12;
    buf[6] = 0x01;
    mock_check(abios_rtc_write_time_date(&buf[0]) == 0 && mock_seen_word(6) == 0x12 && mock_rb_seen[0x12] == 0x12
               && mock_rb_seen[0x16] == 0x88 && mock_rb_seen[0x18] == 0x01);

    // System Services, NMI
    mock_check(abios_a20_enable() == 0 && mock_seen_word(2) == 5 && mock_seen_word(6) == 0x0D && abios_a20_disable() == 0
               && mock_seen_word(6) == 0x0E);
    mock_check(abios_speaker(1331, 32) == 0 && mock_seen_word(6) == 0x0F && mock_seen_word(0x60) == 1331
               && mock_rb_seen[0x66] == 32);
    mock_check(abios_nmi_enable() == 0 && mock_seen_word(2) == 6 && mock_seen_word(6) == 6 && abios_nmi_disable() == 0
               && mock_seen_word(6) == 7);

    // NVRAM: Read/Write send Data Pointer 1 (logical) and 2 (physical) as the Logical ID
    // flags from Return Logical ID Parameters ask.
    mock_reply_word(0x22, 0x1C);
    mock_reply_word(0x24, 0x10);
    mock_check(abios_nvram_read_params(&a, &b) == 0 && mock_seen_word(2) == 7 && a == 0x1C && b == 0x10);
    mock_reply_word(0x16, 3);
    mock_poke_at = 0x12;
    clear_buf();
    lo = (mock_cs() << 4) + (unsigned int)&buf[0];
    hi = mock_cs();
    hi = hi >> 12;
    if (lo < (unsigned int)&buf[0]) hi = hi + 1;
    mock_check(abios_nvram_read(&buf[0], 1, 0x1C, 4) == 0 && mock_seen_word(6) == 8 && buf[0] == 0x5A
               && seen_ptr_is_buf(0x12) && mock_seen_word(0x1A) == lo && mock_seen_word(0x1C) == hi
               && mock_seen_word(0x20) == 1 && mock_seen_word(0x22) == 0x1C && mock_seen_word(0x24) == 4);
    mock_reply_word(0x16, 1);
    clear_buf();
    mock_check(abios_nvram_write(&buf[0], 0, 3, 2) == 0 && mock_seen_word(6) == 9 && buf[0] == 0x5A
               && seen_ptr_is_buf(0x12) && mock_seen_word(0x1A) == 0 && mock_seen_word(0x1C) == 0);
    mock_poke_at = 0;
    mock_check(abios_nvram_recompute_checksum(1) == 0 && mock_seen_word(6) == 0x0B && mock_seen_word(0x20) == 1);

    // DMA
    mock_reply[0x14 - 16] = 15;
    mock_check(abios_dma_read_params() == 0 && mock_seen_word(2) == 8 && abios_rb_byte(ABIOS_DMA_LEVELS) == 15);
    mock_check(abios_dma_allocate(5) == 0 && mock_seen_word(6) == 0x0B && mock_rb_seen[0x1F] == 5
               && abios_dma_deallocate(6) == 0 && mock_seen_word(6) == 0x0C && mock_rb_seen[0x1F] == 6
               && abios_dma_disable(7) == 0 && mock_seen_word(6) == 0x0D && mock_rb_seen[0x1F] == 7);
    mock_reply_word(0x10, 0x5678);
    mock_reply_word(0x12, 0x0001);
    mock_reply_word(0x18, 0x2000);
    mock_reply_word(0x1A, 0x0003);
    mock_check(abios_dma_status(3, &la) == 0 && mock_seen_word(6) == 0x0E && la == 0x32000L);
    mock_check(abios_dma_abort(3, &la, &lb) == 0 && mock_seen_word(6) == 0x0F && la == 0x15678L && lb == 0x32000L);
    mock_check(abios_dma_mem_to_io(0x12345L, 0x3F8L, 0x10000L, 4, 1, 1, 9) == 0 && mock_seen_word(6) == 0x10
               && mock_seen_word(0x10) == 0x2345 && mock_seen_word(0x12) == 1 && mock_seen_word(0x14) == 0x3F8
               && mock_seen_word(0x18) == 0 && mock_seen_word(0x1A) == 1 && mock_rb_seen[0x1C] == 4
               && mock_rb_seen[0x1D] == 1 && mock_rb_seen[0x1E] == 1 && mock_rb_seen[0x1F] == 9);
    mock_check(abios_dma_io_to_mem(1L, 2L, 3L, 0, 0, 0, 1) == 0 && mock_seen_word(6) == 0x11
               && abios_dma_verify(1L, 2L, 3L, 0, 0, 0, 1) == 0 && mock_seen_word(6) == 0x12);

    // POS
    mock_poke_at = 0x16;
    mock_reply_word(0x12, 0x8EFE);
    clear_buf();
    mock_check(abios_pos_read_stored(2, &buf[0], &a) == 0 && mock_seen_word(2) == 9 && mock_seen_word(6) == 0x0B
               && mock_rb_seen[0x10] == 2 && seen_ptr_is_buf(0x16) && buf[0] == 0x5A && (a & 0xFFFF) == 0x8EFE);
    clear_buf();
    mock_check(abios_pos_write_stored(3, &buf[0], 0x1234) == 0 && mock_seen_word(6) == 0x0C
               && mock_seen_word(0x12) == 0x1234 && buf[0] == 0x5A);
    clear_buf();
    mock_check(abios_pos_read_dynamic(0, &buf[0], &a) == 0 && mock_seen_word(6) == 0x0D && buf[0] == 0x5A
               && abios_pos_write_dynamic(1, &buf[0]) == 0 && mock_seen_word(6) == 0x0E && mock_rb_seen[0x10] == 1);
    mock_poke_at = 0;

    // Keyboard Security
    mock_reply[0] = 7;
    mock_check(abios_kbdsec_max_password(&a) == 0 && mock_seen_word(2) == 10 && mock_seen_word(6) == 3 && a == 7);
    mock_check(abios_kbdsec_enable() == 0 && mock_seen_word(6) == 6);
    buf[0] = 0x1E;
    buf[1] = 0x30;
    buf[2] = 0x2E;
    mock_check(abios_kbdsec_write_password(&buf[0], 3) == 0 && mock_seen_word(6) == 0x0B && mock_rb_seen[0x10] == 3
               && mock_rb_seen[0x12] == 0x1E && mock_rb_seen[0x13] == 0x30 && mock_rb_seen[0x14] == 0x2E
               && mock_rb_seen[0x15] == 0);
    mock_check(abios_kbdsec_write_invocation(0x46) == 0 && mock_seen_word(6) == 0x0C && mock_rb_seen[0x10] == 0x46
               && abios_kbdsec_write_match(0x47) == 0 && mock_seen_word(6) == 0x0D && mock_rb_seen[0x10] == 0x47
               && abios_kbdsec_write_filter1(0x2A) == 0 && mock_seen_word(6) == 0x0E && mock_rb_seen[0x10] == 0x2A
               && abios_kbdsec_write_filter2(0x36) == 0 && mock_seen_word(6) == 0x0F && mock_rb_seen[0x10] == 0x36);

    // Generic interface: a service-specific error Return Code comes back unchanged.
    mock_rc = 0x8001;
    abios_rb_begin(abios_lid(ABIOS_DEV_RTC, 0), 0, 0x11);
    abios_rb_set_word(0x10, 0);
    mock_check(abios_rb_start() == 0x8001u && mock_seen_word(0x0C) == 0xFFFFu);

    mock_finish();
    return 0;
}
