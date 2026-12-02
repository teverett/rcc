#ifndef RCC_RT_APPLE2_PRODOS_H
#define RCC_RT_APPLE2_PRODOS_H

// Apple ][ ProDOS 8 MLI wrappers for rcc's 6502 backend (ProDOS 8 Technical
// Reference Manual, ch. 4), built on apple2.c: compile or link apple2.c too.
// Every MLI command is wrapped, plus the system global page values a program
// reads or sets directly.

// Patches mli_trampoline's command byte and parameter-list address without
// calling it.
void mli_patch(unsigned char cmd, int paramsAddr);
// Issues one MLI call (JSR $BF00, cmd byte, parameter-list address) and
// returns its error code (0 = no error).
int mli_call(unsigned char cmd, int paramsAddr);

// Each wrapper below builds its parameter list in its own global array
// (little-endian multi-byte fields), returns the MLI error code, and leaves
// any result fields in that array for the matching accessor to read.
//
// A pathname is the address of a global `unsigned char[]` holding a count
// byte followed by up to 64 characters (no NUL); pd_path() builds one from a
// C string. A data buffer is the address of a global array. An I/O buffer
// must be 1024 bytes and start on a page boundary.

// Copies the NUL-terminated `s` into `dest` as a count-byte pathname and
// returns `dest`'s address.
int pd_path(unsigned char *dest, char *s);

// CREATE ($C0): creates `pathname` with the given access/file-type/
// aux-type/storage-type bytes; the creation date/time are left zero, which
// ProDOS replaces with the current date and time.
int pd_create(int pathname, unsigned char access, unsigned char fileType, int auxType, unsigned char storageType);
// DESTROY ($C1): deletes `pathname`.
int pd_destroy(int pathname);
// RENAME ($C2): renames `pathname` to `newPathname` in the same directory.
int pd_rename(int pathname, int newPathname);
// SET_FILE_INFO ($C3): sets `pathname`'s access, file type, aux type and
// modification date/time (date/time packed as in pd_date()/pd_time()).
int pd_set_file_info(int pathname, unsigned char access, unsigned char fileType, int auxType, int modDate, int modTime);
// GET_FILE_INFO ($C4): reads `pathname`'s directory entry; the accessors
// return what the most recent call wrote. For a volume directory,
// pd_info_aux_type() is the volume's total blocks.
int pd_get_file_info(int pathname);
unsigned char pd_info_access();
unsigned char pd_info_file_type();
int pd_info_aux_type();
unsigned char pd_info_storage_type();
int pd_info_blocks_used();
int pd_info_mod_date();
int pd_info_mod_time();
int pd_info_create_date();
int pd_info_create_time();
// ON_LINE ($C5): writes the volume names of unit `unitNum` (16 bytes) or,
// for unit 0, every online volume (256 bytes) into `dataBuffer`. Each
// 16-byte record is drive/slot/name-length in byte 0 followed by the name.
int pd_on_line(unsigned char unitNum, int dataBuffer);
// SET_PREFIX ($C6) / GET_PREFIX ($C7): sets the prefix to `pathname`, or
// writes the current prefix (count byte + text, at most 64 bytes) into
// `dataBuffer`.
int pd_set_prefix(int pathname);
int pd_get_prefix(int dataBuffer);

// OPEN ($C8): opens `pathname` with `buffer` as its I/O buffer.
int pd_open(int pathname, int buffer);
// The ref_num the most recent pd_open() returned.
unsigned char pd_open_refnum();
// NEWLINE ($C9): makes READ on `refNum` stop after a byte whose value ANDed
// with `enableMask` equals `newlineChar` (mask 0 turns this off).
int pd_newline(unsigned char refNum, unsigned char enableMask, unsigned char newlineChar);
// READ ($CA) / WRITE ($CB): transfers up to `requestCount` bytes between the
// open file `refNum` and `dataBuffer`; the transcount accessors return the
// byte count the most recent call actually moved.
int pd_read(unsigned char refNum, int dataBuffer, int requestCount);
int pd_read_transcount();
int pd_write(unsigned char refNum, int dataBuffer, int requestCount);
int pd_write_transcount();
// CLOSE ($CC) / FLUSH ($CD): closes / writes out `refNum`'s buffers. A
// refNum of 0 means every file open at or above the current level.
int pd_close(unsigned char refNum);
int pd_flush(unsigned char refNum);
// SET_MARK ($CE) / GET_MARK ($CF): sets / reads the file position (0 to
// 16777215) of `refNum`. pd_mark() returns the most recent pd_get_mark().
int pd_set_mark(unsigned char refNum, long position);
int pd_get_mark(unsigned char refNum);
long pd_mark();
// SET_EOF ($D0) / GET_EOF ($D1): sets / reads `refNum`'s file length.
// pd_eof() returns the most recent pd_get_eof().
int pd_set_eof(unsigned char refNum, long eof);
int pd_get_eof(unsigned char refNum);
long pd_eof();
// SET_BUF ($D2) / GET_BUF ($D3): moves `refNum`'s I/O buffer to `buffer` /
// reads its address; pd_buf() returns the most recent pd_get_buf().
int pd_set_buf(unsigned char refNum, int buffer);
int pd_get_buf(unsigned char refNum);
int pd_buf();

// READ_BLOCK ($80) / WRITE_BLOCK ($81): transfers 512-byte block `blockNum`
// of unit `unitNum` (drive in bit 7, slot in bits 6-4) to / from
// `dataBuffer`.
int pd_read_block(unsigned char unitNum, int dataBuffer, int blockNum);
int pd_write_block(unsigned char unitNum, int dataBuffer, int blockNum);
// GET_TIME ($82): has the clock driver, if one is installed, update the
// system date/time read by pd_date()/pd_time().
int pd_get_time();
// ALLOC_INTERRUPT ($40): installs the interrupt handler at `intCode`, which
// must follow ProDOS's handler convention (a CLD first, carry clear on
// return when it serviced the interrupt), so it can't be a C function.
// pd_int_num() returns the slot number ProDOS assigned.
int pd_alloc_interrupt(int intCode);
unsigned char pd_int_num();
// DEALLOC_INTERRUPT ($41): removes the handler installed as `intNum`.
int pd_dealloc_interrupt(unsigned char intNum);
// QUIT ($65): the standard quit (all parameters zero). Only returns on error.
int pd_quit();

// ProDOS system global page ($BF00-$BFFF).
// DATE ($BF90): year in bits 15-9, month in bits 8-5, day in bits 4-0.
int pd_date();
// TIME ($BF92): hour in bits 12-8, minute in bits 5-0.
int pd_time();
// LEVEL ($BF94): the file level OPEN stamps on new files and that CLOSE/
// FLUSH with refNum 0 act at or above.
unsigned char pd_level();
void pd_set_level(unsigned char level);
// MACHID ($BF98): machine type in bits 7, 6 and 3, memory size in bits 5-4,
// an 80-column card in bit 1, a clock in bit 0.
unsigned char pd_machid();
// DEVNUM ($BF30): the unit number of the last device accessed.
unsigned char pd_devnum();
// KVERSION ($BFFF): the version of the running ProDOS kernel.
unsigned char pd_kversion();

#endif
