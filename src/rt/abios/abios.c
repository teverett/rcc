#include "abios.h"

#define ABIOS_MAX_INIT_ENTRIES 32
#define ABIOS_MAX_LOGICAL_IDS 48
#define ABIOS_POOL_BYTES 6144
#define ABIOS_RB_BYTES 256
#define ABIOS_DP_BYTES 96

// Common Data Area layout (manual Figure 2-2): Logical ID k's Device Block and Function
// Transfer Table pointers sit at 8*k; data pointers are stored downward from Data
// Pointer 0, which sits just below the Data Pointer Count word at the end.
#define ABIOS_CDA_DP0 482
#define ABIOS_CDA_DP_COUNT 488

int abios_sysparams[16];
int abios_inittable[384];
unsigned char abios_cda_raw[506];
unsigned char abios_ramext_raw[32];
unsigned char abios_pool[6144];
unsigned char abios_rb[256];

int abios_cda_skew;
int abios_anchor_segment;
int abios_ramext_segment;
int abios_cs;
int abios_num_entries;
int abios_lid_dev[49];
int abios_lid_rblen[49];
// Nonzero when the Request Block being built can't be sent; abios_rb_start() then
// returns it instead of calling ABIOS.
unsigned int abios_rb_refusal;

int abios_tmp;
int abios_tmp2;
int abios_farptr_scratch[2];

int abios_read_cs() {
    asm {
        push cs
        pop ax
        mov [g_abios_tmp], ax
    }
    return abios_tmp;
}

// Returns the segment whose offset 0 is the first paragraph boundary at or after `off`
// in the program's own segment, leaving the distance from `off` to it in abios_tmp2.
unsigned int abios_para_segment(unsigned int off) {
    unsigned int skew;
    skew = (16 - (off & 15)) & 15;
    abios_tmp2 = skew;
    return abios_cs + ((off + skew) >> 4);
}

void abios_cda_set(int off, int value) {
    int idx;
    idx = abios_cda_skew + off;
    abios_cda_raw[idx] = value & 255;
    abios_cda_raw[idx + 1] = (value >> 8) & 255;
}

unsigned int abios_cda_get(int off) {
    int idx;
    unsigned int lo;
    unsigned int hi;
    idx = abios_cda_skew + off;
    lo = abios_cda_raw[idx];
    hi = abios_cda_raw[idx + 1];
    return lo + (hi << 8);
}

void abios_cda_set_lid(int lid, int dbOff, int dbSeg, int fttOff, int fttSeg) {
    abios_cda_set(lid * 8, dbOff);
    abios_cda_set(lid * 8 + 2, dbSeg);
    abios_cda_set(lid * 8 + 4, fttOff);
    abios_cda_set(lid * 8 + 6, fttSeg);
}

// Builds the System Parameters Table (ah = 4) or Initialization Table (ah = 5) at
// `dest`. Returns 0 on success.
int abios_int15_build(int function, int dest) {
    abios_tmp = function * 256;
    abios_tmp2 = dest;
    asm {
        push ds
        push es
        push cs
        pop es
        mov di, [g_abios_tmp2]
        mov ax, [g_abios_ramext_segment]
        mov bx, [g_abios_tmp]
        mov ds, ax
        mov ax, bx
        int 0x15
        jc ABIOS_I15_FAIL
        or ah, ah
        jnz ABIOS_I15_FAIL
        mov ax, 0
        jmp ABIOS_I15_DONE
ABIOS_I15_FAIL:
        mov ax, 1
ABIOS_I15_DONE:
        pop es
        pop ds
        mov [g_abios_tmp], ax
    }
    return abios_tmp;
}

// Far-calls an Initialize Device Block and Function Transfer Table routine with
// (CX) = count, (DX) = first Logical ID, (DS) = the Common Data Area anchor. Returns the
// exception condition in AL.
int abios_call_init(int count, int firstLid, int routineOff, int routineSeg) {
    abios_farptr_scratch[0] = routineOff;
    abios_farptr_scratch[1] = routineSeg;
    abios_tmp = count;
    abios_tmp2 = firstLid;
    asm {
        mov cx, [g_abios_tmp]
        mov dx, [g_abios_tmp2]
        mov ax, [g_abios_anchor_segment]
        push ds
        mov ds, ax
        callf cs:[g_abios_farptr_scratch]
        pop ds
        mov [g_abios_tmp], ax
    }
    return abios_tmp & 255;
}

// ABIOS stores each data pointer as a 32-bit physical address (low word in the offset
// field, high word in the segment field); a real-mode caller has to convert them to
// segment:offset before making any request. An address above 1 MB becomes 0:0.
void abios_translate_data_pointers() {
    int count;
    int i;
    int base;
    unsigned int lo;
    unsigned int hi;
    count = abios_cda_get(ABIOS_CDA_DP_COUNT);
    if (count > ABIOS_DP_BYTES / 6) count = ABIOS_DP_BYTES / 6;
    i = 0;
    while (i < count) {
        base = ABIOS_CDA_DP0 - 6 * i;
        lo = abios_cda_get(base + 2);
        hi = abios_cda_get(base + 4);
        if (hi > 15) {
            abios_cda_set(base + 2, 0);
            abios_cda_set(base + 4, 0);
        } else {
            abios_cda_set(base + 2, lo & 15);
            abios_cda_set(base + 4, (hi << 12) + (lo >> 4));
        }
        i = i + 1;
    }
}

int abios_init() {
    unsigned int off;
    int i;
    int j;
    int base;
    int runningLid;
    int deviceId;
    int numLids;
    int devBlockLen;
    int initOff;
    int initSeg;
    int rbLen;
    int fttLen;
    int dpLen;
    int need;
    int poolUsed;
    int dpUsed;
    int poolOff;
    int fttOff;
    int fttSeg;
    int dbOff;
    int dbSeg;
    int foundInternal;

    abios_cs = abios_read_cs();
    i = 0;
    while (i <= ABIOS_MAX_LOGICAL_IDS) {
        abios_lid_dev[i] = -1;
        abios_lid_rblen[i] = 0;
        i = i + 1;
    }

    // INT 15h/04h and /05h take (DS) = a RAM extension area; with no extensions it must
    // point at a header whose length field is 0.
    off = (unsigned int)&abios_ramext_raw[0];
    abios_ramext_segment = abios_para_segment(off);
    i = 0;
    while (i < 16) {
        abios_ramext_raw[abios_tmp2 + i] = 0;
        i = i + 1;
    }
    abios_ramext_raw[abios_tmp2] = 0x55;
    abios_ramext_raw[abios_tmp2 + 1] = 0xAA;

    if (abios_int15_build(4, (int)&abios_sysparams[0]) != 0) return ABIOS_INIT_NOT_PRESENT;
    abios_num_entries = abios_sysparams[15];
    if (abios_num_entries <= 0) return ABIOS_INIT_NOT_PRESENT;
    if (abios_num_entries > ABIOS_MAX_INIT_ENTRIES) return ABIOS_INIT_TOO_LARGE;
    if (abios_int15_build(5, (int)&abios_inittable[0]) != 0) return ABIOS_INIT_NOT_PRESENT;

    off = (unsigned int)&abios_cda_raw[0];
    abios_anchor_segment = abios_para_segment(off);
    abios_cda_skew = abios_tmp2;
    i = 0;
    while (i < 490) {
        abios_cda_raw[abios_cda_skew + i] = 0;
        i = i + 1;
    }
    abios_cda_set(0, ABIOS_CDA_DP0);
    abios_cda_set(2, ABIOS_MAX_LOGICAL_IDS);
    abios_cda_set(ABIOS_CDA_DP_COUNT, 0);

    poolUsed = 0;
    dpUsed = 0;
    foundInternal = 0;
    runningLid = 2;
    i = 0;
    while (i < abios_num_entries) {
        base = i * 12;
        deviceId = abios_inittable[base + 0];
        numLids = abios_inittable[base + 1];
        devBlockLen = abios_inittable[base + 2];
        initOff = abios_inittable[base + 3];
        initSeg = abios_inittable[base + 4];
        rbLen = abios_inittable[base + 5];
        fttLen = abios_inittable[base + 6];
        dpLen = abios_inittable[base + 7];

        if (numLids < 0 || runningLid + numLids - 1 > ABIOS_MAX_LOGICAL_IDS) return ABIOS_INIT_TOO_LARGE;

        need = -1;
        if (numLids > 0 && devBlockLen >= 0 && fttLen >= 0 && devBlockLen <= ABIOS_POOL_BYTES
            && fttLen <= ABIOS_POOL_BYTES && dpLen >= 0 && dpUsed + dpLen <= ABIOS_DP_BYTES) {
            need = ((fttLen + 1) & -2) + numLids * ((devBlockLen + 1) & -2);
            if (devBlockLen > ABIOS_POOL_BYTES / numLids || poolUsed + need > ABIOS_POOL_BYTES) need = -1;
        }

        if (need < 0) {
            if (deviceId == ABIOS_DEV_INTERNAL) return ABIOS_INIT_TOO_LARGE;
        } else {
            poolOff = (unsigned int)&abios_pool[poolUsed];
            fttOff = 0;
            fttSeg = 0;
            if (fttLen > 0) {
                fttOff = poolOff;
                fttSeg = abios_cs;
            }
            j = 0;
            while (j < numLids) {
                dbOff = 0;
                dbSeg = 0;
                if (devBlockLen > 0) {
                    dbOff = poolOff + ((fttLen + 1) & -2) + j * ((devBlockLen + 1) & -2);
                    dbSeg = abios_cs;
                }
                abios_cda_set_lid(runningLid + j, dbOff, dbSeg, fttOff, fttSeg);
                j = j + 1;
            }
            dpUsed = dpUsed + dpLen;
            if (abios_call_init(numLids, runningLid, initOff, initSeg) == 0) {
                poolUsed = poolUsed + need;
                if (deviceId == ABIOS_DEV_INTERNAL) foundInternal = 1;
                if (devBlockLen > 0 && fttLen > 0) {
                    j = 0;
                    while (j < numLids) {
                        abios_lid_dev[runningLid + j] = deviceId;
                        abios_lid_rblen[runningLid + j] = rbLen;
                        j = j + 1;
                    }
                }
            } else {
                j = 0;
                while (j < numLids) {
                    abios_cda_set_lid(runningLid + j, 0, 0, 0, 0);
                    j = j + 1;
                }
            }
        }

        runningLid = runningLid + numLids;
        i = i + 1;
    }

    if (foundInternal == 0) return ABIOS_INIT_NO_INTERNAL;
    abios_translate_data_pointers();
    return ABIOS_INIT_OK;
}

int abios_lid(int deviceId, int index) {
    int lid;
    lid = 1;
    while (lid <= ABIOS_MAX_LOGICAL_IDS) {
        if (abios_lid_dev[lid] == deviceId) {
            if (index == 0) return lid;
            index = index - 1;
        }
        lid = lid + 1;
    }
    return -1;
}

int abios_lid_device(int lid) {
    if (lid < 0 || lid > ABIOS_MAX_LOGICAL_IDS) return -1;
    return abios_lid_dev[lid];
}

int abios_lid_rb_length(int lid) {
    if (lid < 0 || lid > ABIOS_MAX_LOGICAL_IDS) return 0;
    return abios_lid_rblen[lid];
}

void abios_rb_set_byte(int offset, int value) {
    abios_rb[offset] = value & 255;
}

void abios_rb_set_word(int offset, int value) {
    abios_rb[offset] = value & 255;
    abios_rb[offset + 1] = (value >> 8) & 255;
}

void abios_rb_set_long(int offset, long value) {
    int i;
    i = 0;
    while (i < 4) {
        abios_rb[offset + i] = value & 255;
        value = value >> 8;
        i = i + 1;
    }
}

void abios_rb_set_ptr(int offset, unsigned char *p) {
    abios_rb_set_word(offset, (unsigned int)p);
    abios_rb_set_word(offset + 2, abios_cs);
}

void abios_rb_set_data_ptrs(int lidFlags, unsigned char *p) {
    unsigned int off;
    unsigned int lo;
    unsigned int hi;
    if (lidFlags & 1) abios_rb_set_ptr(0x12, p);
    if (lidFlags & 2) {
        off = (unsigned int)p;
        lo = (abios_cs << 4) + off;
        hi = abios_cs;
        hi = hi >> 12;
        if (lo < off) hi = hi + 1;
        abios_rb_set_word(0x1A, lo);
        abios_rb_set_word(0x1C, hi);
    }
}

int abios_rb_byte(int offset) {
    return abios_rb[offset];
}

unsigned int abios_rb_word(int offset) {
    unsigned int lo;
    unsigned int hi;
    lo = abios_rb[offset];
    hi = abios_rb[offset + 1];
    return lo + (hi << 8);
}

long abios_rb_long(int offset) {
    long v;
    v = abios_rb_word(offset + 2);
    v = (v << 16) + abios_rb_word(offset);
    return v;
}

void abios_rb_begin(int lid, int unit, int function) {
    int i;
    int len;
    i = 0;
    while (i < ABIOS_RB_BYTES) {
        abios_rb[i] = 0;
        i = i + 1;
    }
    abios_rb_refusal = 0;
    if (lid < 1 || lid > ABIOS_MAX_LOGICAL_IDS || abios_lid_dev[lid] < 0) {
        abios_rb_refusal = ABIOS_RC_INVALID_LID;
        len = 0;
    } else if (function == 1) {
        len = 0x20;
    } else {
        len = abios_lid_rblen[lid];
        if (len < 0x10 || len > ABIOS_RB_BYTES) abios_rb_refusal = ABIOS_RC_INVALID_RB_LENGTH;
    }
    abios_rb_set_word(0x00, len);
    abios_rb_set_word(0x02, lid);
    abios_rb_set_word(0x04, unit);
    abios_rb_set_word(0x06, function);
    abios_rb_set_word(0x0C, ABIOS_RC_NOT_VALID);
}

// ABIOS Transfer Convention (manual Figure 4-6): push the anchor segment, the Request
// Block's segment and offset, and 8 bytes of placeholder for the Device Block and
// Function Transfer Table pointers, then far-call the Common Start Routine, whose
// pointer is the first doubleword of the System Parameters Table. The caller pops all
// 14 bytes.
unsigned int abios_rb_start() {
    if (abios_rb_refusal != 0) {
        abios_rb_set_word(0x0C, abios_rb_refusal);
        return abios_rb_refusal;
    }
    asm {
        mov ax, [g_abios_anchor_segment]
        push ax
        push cs
        mov ax, g_abios_rb
        push ax
        sub sp, 8
        callf [g_abios_sysparams]
        add sp, 14
    }
    return abios_rb_word(0x0C);
}

// Starts `function` on the first Logical ID of `deviceId`, unit 0.
void abios_begin_dev(int deviceId, int function) {
    abios_rb_begin(abios_lid(deviceId, 0), 0, function);
}

unsigned int abios_ping(int lid) {
    abios_rb_begin(lid, 0, 1);
    return abios_rb_start();
}

int abios_ping_interrupt_level() {
    return abios_rb[0x10];
}

int abios_ping_arbitration_level() {
    return abios_rb[0x11];
}

int abios_ping_device_id() {
    return abios_rb_word(0x12);
}

int abios_ping_unit_count() {
    return abios_rb_word(0x14);
}

int abios_ping_flags() {
    return abios_rb_word(0x16);
}

int abios_ping_rb_length() {
    return abios_rb_word(0x18);
}

int abios_ping_secondary_device_id() {
    return abios_rb[0x1A];
}

int abios_ping_revision() {
    return abios_rb[0x1B];
}

unsigned char abios_keyboard_available() {
    return abios_lid(ABIOS_DEV_KEYBOARD, 0) >= 0;
}

unsigned char abios_video_available() {
    return abios_lid(ABIOS_DEV_VIDEO, 0) >= 0;
}

unsigned int abios_ping_keyboard() {
    return abios_ping(abios_lid(ABIOS_DEV_KEYBOARD, 0));
}

unsigned int abios_ping_video() {
    return abios_ping(abios_lid(ABIOS_DEV_VIDEO, 0));
}

unsigned int abios_video_read_params() {
    abios_begin_dev(ABIOS_DEV_VIDEO, 0x03);
    return abios_rb_start();
}

unsigned int abios_video_set_mode(int mode, int scanLines, int controlFlags, int charBlocks, int blocksToLoad) {
    abios_begin_dev(ABIOS_DEV_VIDEO, 0x05);
    abios_rb_set_word(0x1A, controlFlags);
    abios_rb_set_byte(0x1C, scanLines);
    abios_rb_set_word(0x1E, mode);
    abios_rb_set_word(0x24, charBlocks);
    abios_rb_set_word(0x26, blocksToLoad);
    return abios_rb_start();
}

unsigned int abios_video_rom_fonts(unsigned char *buf) {
    abios_begin_dev(ABIOS_DEV_VIDEO, 0x0B);
    abios_rb_set_ptr(0x12, buf);
    return abios_rb_start();
}

unsigned int abios_video_save_env(unsigned char *buf, int states) {
    abios_begin_dev(ABIOS_DEV_VIDEO, 0x0C);
    abios_rb_set_ptr(0x12, buf);
    abios_rb_set_word(0x2C, states);
    return abios_rb_start();
}

unsigned int abios_video_restore_env(unsigned char *buf, int states, int clearBuffer) {
    abios_begin_dev(ABIOS_DEV_VIDEO, 0x0D);
    abios_rb_set_ptr(0x12, buf);
    abios_rb_set_word(0x1A, clearBuffer & 1);
    abios_rb_set_word(0x2C, states);
    return abios_rb_start();
}

unsigned int abios_video_select_char_blocks(int charBlocks) {
    abios_begin_dev(ABIOS_DEV_VIDEO, 0x0E);
    abios_rb_set_word(0x24, charBlocks);
    return abios_rb_start();
}

unsigned int abios_video_load_font(int function, unsigned char *font, int count, int genType, int height, int block,
                                   int first) {
    abios_begin_dev(ABIOS_DEV_VIDEO, function);
    abios_rb_set_ptr(0x12, font);
    abios_rb_set_word(0x18, count);
    abios_rb_set_byte(0x1D, genType);
    abios_rb_set_word(0x22, height);
    abios_rb_set_word(0x24, block);
    abios_rb_set_word(0x28, first);
    return abios_rb_start();
}

unsigned int abios_video_alpha_load(unsigned char *font, int count, int genType, int height, int block, int first) {
    return abios_video_load_font(0x0F, font, count, genType, height, block, first);
}

unsigned int abios_video_enhanced_alpha_load(unsigned char *font, int count, int genType, int height, int block,
                                             int first) {
    return abios_video_load_font(0x10, font, count, genType, height, block, first);
}

unsigned int abios_video_read_palette(int reg, int *value) {
    unsigned int rc;
    abios_begin_dev(ABIOS_DEV_VIDEO, 0x11);
    abios_rb_set_word(0x32, reg);
    rc = abios_rb_start();
    *value = abios_rb_word(0x34);
    return rc;
}

unsigned int abios_video_write_palette(int reg, int value) {
    abios_begin_dev(ABIOS_DEV_VIDEO, 0x12);
    abios_rb_set_word(0x32, reg);
    abios_rb_set_word(0x34, value);
    return abios_rb_start();
}

unsigned int abios_video_read_color(int reg, int *red, int *green, int *blue) {
    unsigned int rc;
    abios_begin_dev(ABIOS_DEV_VIDEO, 0x13);
    abios_rb_set_word(0x2A, reg);
    rc = abios_rb_start();
    *red = abios_rb_word(0x2C);
    *green = abios_rb_word(0x2E);
    *blue = abios_rb_word(0x30);
    return rc;
}

unsigned int abios_video_write_color(int reg, int red, int green, int blue, int controlFlags) {
    abios_begin_dev(ABIOS_DEV_VIDEO, 0x14);
    abios_rb_set_word(0x1A, controlFlags);
    abios_rb_set_word(0x2A, reg);
    abios_rb_set_word(0x2C, red);
    abios_rb_set_word(0x2E, green);
    abios_rb_set_word(0x30, blue);
    return abios_rb_start();
}

unsigned int abios_video_read_color_block(unsigned char *buf, int first, int count) {
    abios_begin_dev(ABIOS_DEV_VIDEO, 0x15);
    abios_rb_set_ptr(0x12, buf);
    abios_rb_set_word(0x18, count);
    abios_rb_set_word(0x2A, first);
    return abios_rb_start();
}

unsigned int abios_video_write_color_block(unsigned char *buf, int first, int count, int controlFlags) {
    abios_begin_dev(ABIOS_DEV_VIDEO, 0x16);
    abios_rb_set_ptr(0x12, buf);
    abios_rb_set_word(0x18, count);
    abios_rb_set_word(0x1A, controlFlags);
    abios_rb_set_word(0x2A, first);
    return abios_rb_start();
}

unsigned int abios_dev_simple(int deviceId, int function) {
    abios_begin_dev(deviceId, function);
    return abios_rb_start();
}

unsigned int abios_dev_byte(int deviceId, int function, int offset, int value) {
    abios_begin_dev(deviceId, function);
    abios_rb_set_byte(offset, value);
    return abios_rb_start();
}

unsigned int abios_rtc_read_params() {
    return abios_dev_simple(ABIOS_DEV_RTC, 0x03);
}

unsigned int abios_rtc_set_24_hour(int on) {
    if (on) return abios_dev_byte(ABIOS_DEV_RTC, 0x04, 0x19, 2);
    return abios_dev_byte(ABIOS_DEV_RTC, 0x04, 0x19, 0);
}

unsigned int abios_rtc_cancel_alarm() {
    return abios_dev_simple(ABIOS_DEV_RTC, 0x0C);
}

unsigned int abios_rtc_cancel_periodic() {
    return abios_dev_simple(ABIOS_DEV_RTC, 0x0E);
}

unsigned int abios_rtc_cancel_update_ended() {
    return abios_dev_simple(ABIOS_DEV_RTC, 0x10);
}

unsigned int abios_rtc_read_time_date(unsigned char *buf) {
    unsigned int rc;
    int i;
    abios_begin_dev(ABIOS_DEV_RTC, 0x11);
    rc = abios_rb_start();
    if (rc == ABIOS_RC_OK) {
        i = 0;
        while (i < 7) {
            buf[i] = abios_rb[0x12 + i];
            i = i + 1;
        }
    }
    return rc;
}

unsigned int abios_rtc_write_time_date(unsigned char *buf) {
    int i;
    abios_begin_dev(ABIOS_DEV_RTC, 0x12);
    i = 0;
    while (i < 7) {
        abios_rb[0x12 + i] = buf[i];
        i = i + 1;
    }
    return abios_rb_start();
}

unsigned int abios_a20_enable() {
    return abios_dev_simple(ABIOS_DEV_SYSTEM, 0x0D);
}

unsigned int abios_a20_disable() {
    return abios_dev_simple(ABIOS_DEV_SYSTEM, 0x0E);
}

unsigned int abios_speaker(int divisor, int duration) {
    abios_begin_dev(ABIOS_DEV_SYSTEM, 0x0F);
    abios_rb_set_word(0x60, divisor);
    abios_rb_set_byte(0x66, duration);
    return abios_rb_start();
}

unsigned int abios_nmi_enable() {
    return abios_dev_simple(ABIOS_DEV_NMI, 0x06);
}

unsigned int abios_nmi_disable() {
    return abios_dev_simple(ABIOS_DEV_NMI, 0x07);
}

unsigned int abios_nvram_read_params(int *userStart, int *userLength) {
    unsigned int rc;
    rc = abios_dev_simple(ABIOS_DEV_NVRAM, 0x03);
    *userStart = abios_rb_word(0x22);
    *userLength = abios_rb_word(0x24);
    return rc;
}

// Read (08h) and Write (09h) pass the buffer through Data Pointer 1 and/or 2, whichever
// Return Logical ID Parameters says this Logical ID uses.
unsigned int abios_nvram_transfer(int function, unsigned char *buf, int flags, int address, int count) {
    int lid;
    unsigned int rc;
    int lidFlags;
    lid = abios_lid(ABIOS_DEV_NVRAM, 0);
    rc = abios_ping(lid);
    if (rc != ABIOS_RC_OK) return rc;
    lidFlags = abios_ping_flags();
    abios_rb_begin(lid, 0, function);
    abios_rb_set_data_ptrs(lidFlags, buf);
    abios_rb_set_word(0x20, flags);
    abios_rb_set_word(0x22, address);
    abios_rb_set_word(0x24, count);
    return abios_rb_start();
}

unsigned int abios_nvram_read(unsigned char *buf, int flags, int address, int count) {
    return abios_nvram_transfer(0x08, buf, flags, address, count);
}

unsigned int abios_nvram_write(unsigned char *buf, int flags, int address, int count) {
    return abios_nvram_transfer(0x09, buf, flags, address, count);
}

unsigned int abios_nvram_recompute_checksum(int flags) {
    abios_begin_dev(ABIOS_DEV_NVRAM, 0x0B);
    abios_rb_set_word(0x20, flags);
    return abios_rb_start();
}

unsigned int abios_dma_read_params() {
    return abios_dev_simple(ABIOS_DEV_DMA, 0x03);
}

unsigned int abios_dma_allocate(int level) {
    return abios_dev_byte(ABIOS_DEV_DMA, 0x0B, 0x1F, level);
}

unsigned int abios_dma_deallocate(int level) {
    return abios_dev_byte(ABIOS_DEV_DMA, 0x0C, 0x1F, level);
}

unsigned int abios_dma_disable(int level) {
    return abios_dev_byte(ABIOS_DEV_DMA, 0x0D, 0x1F, level);
}

unsigned int abios_dma_status(int level, long *remaining) {
    unsigned int rc;
    rc = abios_dev_byte(ABIOS_DEV_DMA, 0x0E, 0x1F, level);
    *remaining = abios_rb_long(0x18);
    return rc;
}

unsigned int abios_dma_abort(int level, long *address, long *remaining) {
    unsigned int rc;
    rc = abios_dev_byte(ABIOS_DEV_DMA, 0x0F, 0x1F, level);
    *address = abios_rb_long(0x10);
    *remaining = abios_rb_long(0x18);
    return rc;
}

unsigned int abios_dma_program(int function, long memory, long io, long count, int mode, int control1, int control2,
                               int level) {
    abios_begin_dev(ABIOS_DEV_DMA, function);
    abios_rb_set_long(0x10, memory);
    abios_rb_set_long(0x14, io);
    abios_rb_set_long(0x18, count);
    abios_rb_set_byte(0x1C, mode);
    abios_rb_set_byte(0x1D, control1);
    abios_rb_set_byte(0x1E, control2);
    abios_rb_set_byte(0x1F, level);
    return abios_rb_start();
}

unsigned int abios_dma_mem_to_io(long memory, long io, long count, int mode, int control1, int control2, int level) {
    return abios_dma_program(0x10, memory, io, count, mode, control1, control2, level);
}

unsigned int abios_dma_io_to_mem(long memory, long io, long count, int mode, int control1, int control2, int level) {
    return abios_dma_program(0x11, memory, io, count, mode, control1, control2, level);
}

unsigned int abios_dma_verify(long memory, long io, long count, int mode, int control1, int control2, int level) {
    return abios_dma_program(0x12, memory, io, count, mode, control1, control2, level);
}

unsigned int abios_pos_request(int function, int slot, unsigned char *buf, int id) {
    abios_begin_dev(ABIOS_DEV_POS, function);
    abios_rb_set_byte(0x10, slot);
    abios_rb_set_word(0x12, id);
    abios_rb_set_ptr(0x16, buf);
    return abios_rb_start();
}

unsigned int abios_pos_read_stored(int slot, unsigned char *buf, int *adapterId) {
    unsigned int rc;
    rc = abios_pos_request(0x0B, slot, buf, 0);
    *adapterId = abios_rb_word(0x12);
    return rc;
}

unsigned int abios_pos_write_stored(int slot, unsigned char *buf, int adapterId) {
    return abios_pos_request(0x0C, slot, buf, adapterId);
}

unsigned int abios_pos_read_dynamic(int slot, unsigned char *buf, int *cardId) {
    unsigned int rc;
    rc = abios_pos_request(0x0D, slot, buf, 0);
    *cardId = abios_rb_word(0x12);
    return rc;
}

unsigned int abios_pos_write_dynamic(int slot, unsigned char *buf) {
    return abios_pos_request(0x0E, slot, buf, 0);
}

unsigned int abios_kbdsec_max_password(int *length) {
    unsigned int rc;
    rc = abios_dev_simple(ABIOS_DEV_KBD_SECURITY, 0x03);
    *length = abios_rb[0x10];
    return rc;
}

unsigned int abios_kbdsec_enable() {
    return abios_dev_simple(ABIOS_DEV_KBD_SECURITY, 0x06);
}

unsigned int abios_kbdsec_write_password(unsigned char *scanCodes, int length) {
    int i;
    abios_begin_dev(ABIOS_DEV_KBD_SECURITY, 0x0B);
    abios_rb_set_byte(0x10, length);
    i = 0;
    while (i < length && i < 7) {
        abios_rb[0x12 + i] = scanCodes[i];
        i = i + 1;
    }
    return abios_rb_start();
}

unsigned int abios_kbdsec_write_invocation(int scanCode) {
    return abios_dev_byte(ABIOS_DEV_KBD_SECURITY, 0x0C, 0x10, scanCode);
}

unsigned int abios_kbdsec_write_match(int scanCode) {
    return abios_dev_byte(ABIOS_DEV_KBD_SECURITY, 0x0D, 0x10, scanCode);
}

unsigned int abios_kbdsec_write_filter1(int scanCode) {
    return abios_dev_byte(ABIOS_DEV_KBD_SECURITY, 0x0E, 0x10, scanCode);
}

unsigned int abios_kbdsec_write_filter2(int scanCode) {
    return abios_dev_byte(ABIOS_DEV_KBD_SECURITY, 0x0F, 0x10, scanCode);
}
