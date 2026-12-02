#ifndef RCC_RT_ABIOS_H
#define RCC_RT_ABIOS_H

// Advanced BIOS (ABIOS) client library for `--target=8086-dos`, built from IBM's "PS/2 and
// PC BIOS Interface Technical Reference" (May 1988), Advanced BIOS part. ABIOS is the
// request-block interface PS/2 Model 50/60/70/80 firmware exposes alongside the
// conventional `INT 10h`/`13h`/`16h` BIOS that `src/rt/pcbios/` wraps. No emulator
// available to this project implements ABIOS, so the library has never run against real
// firmware; `tests/run_abios_tests.sh` runs it under DOSBox-X against a mock ABIOS that
// follows the manual's data structures and transfer convention.
//
// abios_init() performs the manual's real-mode initialization (Section 3): it builds the
// System Parameters Table (`INT 15h`/`04h`) and Initialization Table (`INT 15h`/`05h`),
// builds a Common Data Area, allocates Device Blocks and Function Transfer Tables from a
// fixed pool, calls every entry's Initialize Device Block and Function Transfer Table
// routine, then converts the data pointers ABIOS stored as physical addresses into
// segment:offset form. Every device the Initialization Table reports is initialized, as
// long as it fits the fixed capacity below; an entry that doesn't fit is left as a null
// Common Data Area entry. Protected-mode tables are never built.
//
// Requests use the ABIOS Transfer Convention (a far call through the Common Start
// Routine with one shared Request Block). Only single-staged functions can be completed
// this way. A multistaged function (one whose Return Code can be 0001h Stage On Interrupt,
// 0002h Stage On Time, 0005h or 0009h) needs the caller to field the device's hardware
// interrupt and call the Interrupt routine, which this library does not do. That rules
// out the data-transfer functions of Diskette, Disk, Keyboard, Parallel Port,
// Asynchronous Communications, System Timer, Pointing Device and the NMI Continuous Read,
// plus the Real-Time Clock's alarm, periodic and update-ended interrupts. The typed
// wrappers below cover every single-staged function of Video, Real-Time Clock, System
// Services, NMI, NVRAM, DMA, POS and Keyboard Security. The single-staged configuration
// and status functions of the other devices (for example Read Device Parameters, Async
// Return Line Status) are reachable through the generic abios_rb_* interface. System
// Services' Switch To Real Mode (0Bh) only applies to a protected-mode caller and is not
// wrapped.
//
// Capacity: 48 Logical IDs, 32 Initialization Table entries, a 6144-byte pool for Device
// Blocks and Function Transfer Tables, 16 data pointers, and a 256-byte Request Block.
// abios_init() returns ABIOS_INIT_TOO_LARGE if the Initialization Table needs more Logical
// IDs or entries than that, or if a Device ID 0 entry doesn't fit.
//
// Every structure ABIOS addresses by segment alone (the Common Data Area and the RAM
// extension terminator passed to `INT 15h`) sits at a runtime-computed segment whose
// offset 0 is the first paragraph boundary inside its own array.

#define ABIOS_INIT_OK 0
#define ABIOS_INIT_NOT_PRESENT 1
#define ABIOS_INIT_TOO_LARGE 2
#define ABIOS_INIT_NO_INTERNAL 3

#define ABIOS_DEV_INTERNAL 0
#define ABIOS_DEV_DISKETTE 1
#define ABIOS_DEV_DISK 2
#define ABIOS_DEV_VIDEO 3
#define ABIOS_DEV_KEYBOARD 4
#define ABIOS_DEV_PARALLEL 5
#define ABIOS_DEV_ASYNC 6
#define ABIOS_DEV_TIMER 7
#define ABIOS_DEV_RTC 8
#define ABIOS_DEV_SYSTEM 9
#define ABIOS_DEV_NMI 10
#define ABIOS_DEV_POINTING 11
#define ABIOS_DEV_NVRAM 14
#define ABIOS_DEV_DMA 15
#define ABIOS_DEV_POS 16
#define ABIOS_DEV_KBD_SECURITY 22

#define ABIOS_RC_OK 0
#define ABIOS_RC_INVALID_LID 0xC000u
#define ABIOS_RC_INVALID_FUNCTION 0xC001u
#define ABIOS_RC_INVALID_RB_LENGTH 0xC004u
#define ABIOS_RC_INVALID_PARAMETER 0xC005u
#define ABIOS_RC_NOT_VALID 0xFFFFu

int abios_init();

// The `index`-th (0-based) initialized Logical ID with this Device ID, or -1.
int abios_lid(int deviceId, int index);
// Device ID / Request Block length the Initialization Table gave Logical ID `lid`
// (-1 / 0 for a Logical ID abios_init() did not initialize).
int abios_lid_device(int lid);
int abios_lid_rb_length(int lid);

// Generic request interface. abios_rb_begin() zeroes the Request Block and fills its
// functional parameters (length, Logical ID, unit, function, Return Code = FFFFh);
// abios_rb_set_*() fill service-specific fields at their manual offsets;
// abios_rb_start() calls the Common Start Routine and returns the Return Code. If `lid`
// was not initialized, abios_rb_start() returns ABIOS_RC_INVALID_LID without calling
// ABIOS; if the Logical ID's Request Block is longer than 256 bytes it returns
// ABIOS_RC_INVALID_RB_LENGTH.
void abios_rb_begin(int lid, int unit, int function);
void abios_rb_set_byte(int offset, int value);
void abios_rb_set_word(int offset, int value);
void abios_rb_set_long(int offset, long value);
// A real-mode logical (segment:offset) pointer to `p`.
void abios_rb_set_ptr(int offset, unsigned char *p);
// Data Pointer 1 (logical, +12h) and/or Data Pointer 2 (physical, +1Ah) for a Read,
// Write or Additional Data Transfer function, as selected by bits 1-0 of the Logical ID
// flags Return Logical ID Parameters reports (abios_ping_flags()).
void abios_rb_set_data_ptrs(int lidFlags, unsigned char *p);
unsigned int abios_rb_start();
int abios_rb_byte(int offset);
unsigned int abios_rb_word(int offset);
long abios_rb_long(int offset);

// Function 01h, Return Logical ID Parameters, for any Logical ID; the accessors decode
// the reply.
unsigned int abios_ping(int lid);
int abios_ping_interrupt_level();
int abios_ping_arbitration_level();
int abios_ping_device_id();
int abios_ping_unit_count();
int abios_ping_flags();
int abios_ping_rb_length();
int abios_ping_secondary_device_id();
int abios_ping_revision();

unsigned char abios_keyboard_available();
unsigned char abios_video_available();
unsigned int abios_ping_keyboard();
unsigned int abios_ping_video();

// Video (Device ID 3). Read Device Parameters' outputs are read with abios_rb_byte()/
// abios_rb_word() at these offsets.
#define ABIOS_VIDEO_SCAN_LINES 0x1C
#define ABIOS_VIDEO_MODE 0x1E
#define ABIOS_VIDEO_MONITOR 0x20
#define ABIOS_VIDEO_CHAR_HEIGHT 0x22
#define ABIOS_VIDEO_CHAR_BLOCKS 0x24
#define ABIOS_VIDEO_FONT_INFO_SIZE 0x2A
#define ABIOS_VIDEO_SAVE_HEADER_SIZE 0x2E
#define ABIOS_VIDEO_SAVE_HW_SIZE 0x30
#define ABIOS_VIDEO_SAVE_DEVBLOCK_SIZE 0x32
#define ABIOS_VIDEO_SAVE_DAC_SIZE 0x34
unsigned int abios_video_read_params();
unsigned int abios_video_set_mode(int mode, int scanLines, int controlFlags, int charBlocks, int blocksToLoad);
unsigned int abios_video_rom_fonts(unsigned char *buf);
unsigned int abios_video_save_env(unsigned char *buf, int states);
unsigned int abios_video_restore_env(unsigned char *buf, int states, int clearBuffer);
unsigned int abios_video_select_char_blocks(int charBlocks);
unsigned int abios_video_alpha_load(unsigned char *font, int count, int genType, int height, int block, int first);
unsigned int abios_video_enhanced_alpha_load(unsigned char *font, int count, int genType, int height, int block, int first);
unsigned int abios_video_read_palette(int reg, int *value);
unsigned int abios_video_write_palette(int reg, int value);
unsigned int abios_video_read_color(int reg, int *red, int *green, int *blue);
unsigned int abios_video_write_color(int reg, int red, int green, int blue, int controlFlags);
unsigned int abios_video_read_color_block(unsigned char *buf, int first, int count);
unsigned int abios_video_write_color_block(unsigned char *buf, int first, int count, int controlFlags);

// Real-Time Clock (Device ID 8). Times and dates are BCD; `buf` holds hours, minutes,
// seconds, century, year, month, day.
#define ABIOS_RTC_RATE 0x10
#define ABIOS_RTC_STATUS 0x11
#define ABIOS_RTC_ALARM_HOURS 0x12
#define ABIOS_RTC_ALARM_MINUTES 0x13
#define ABIOS_RTC_ALARM_SECONDS 0x14
unsigned int abios_rtc_read_params();
unsigned int abios_rtc_set_24_hour(int on);
unsigned int abios_rtc_cancel_alarm();
unsigned int abios_rtc_cancel_periodic();
unsigned int abios_rtc_cancel_update_ended();
unsigned int abios_rtc_read_time_date(unsigned char *buf);
unsigned int abios_rtc_write_time_date(unsigned char *buf);

// System Services (Device ID 9).
unsigned int abios_a20_enable();
unsigned int abios_a20_disable();
unsigned int abios_speaker(int divisor, int duration);

// NMI (Device ID 0Ah).
unsigned int abios_nmi_enable();
unsigned int abios_nmi_disable();

// NVRAM (Device ID 0Eh). `flags` is the manual's Flag Word: bit 0 selects extended RAM,
// bit 15 leaves NMI disabled on exit.
unsigned int abios_nvram_read_params(int *userStart, int *userLength);
unsigned int abios_nvram_read(unsigned char *buf, int flags, int address, int count);
unsigned int abios_nvram_write(unsigned char *buf, int flags, int address, int count);
unsigned int abios_nvram_recompute_checksum(int flags);

// DMA (Device ID 0Fh). Read Device Parameters' outputs are read with abios_rb_byte()/
// abios_rb_word() at these offsets.
#define ABIOS_DMA_MAX_ADDRESS_MB 0x10
#define ABIOS_DMA_MAX_TRANSFER_KB 0x12
#define ABIOS_DMA_LEVELS 0x14
#define ABIOS_DMA_CHANNELS 0x15
unsigned int abios_dma_read_params();
unsigned int abios_dma_allocate(int level);
unsigned int abios_dma_deallocate(int level);
unsigned int abios_dma_disable(int level);
unsigned int abios_dma_status(int level, long *remaining);
unsigned int abios_dma_abort(int level, long *address, long *remaining);
unsigned int abios_dma_mem_to_io(long memory, long io, long count, int mode, int control1, int control2, int level);
unsigned int abios_dma_io_to_mem(long memory, long io, long count, int mode, int control1, int control2, int level);
unsigned int abios_dma_verify(long memory, long io, long count, int mode, int control1, int control2, int level);

// POS (Device ID 10h). Slot 0 is the system board (1 byte of data), slots 1-8 adapters
// (4 bytes).
unsigned int abios_pos_read_stored(int slot, unsigned char *buf, int *adapterId);
unsigned int abios_pos_write_stored(int slot, unsigned char *buf, int adapterId);
unsigned int abios_pos_read_dynamic(int slot, unsigned char *buf, int *cardId);
unsigned int abios_pos_write_dynamic(int slot, unsigned char *buf);

// Keyboard Security (Device ID 16h). A password is 1 to 7 scan codes.
unsigned int abios_kbdsec_max_password(int *length);
unsigned int abios_kbdsec_enable();
unsigned int abios_kbdsec_write_password(unsigned char *scanCodes, int length);
unsigned int abios_kbdsec_write_invocation(int scanCode);
unsigned int abios_kbdsec_write_match(int scanCode);
unsigned int abios_kbdsec_write_filter1(int scanCode);
unsigned int abios_kbdsec_write_filter2(int scanCode);

#endif
