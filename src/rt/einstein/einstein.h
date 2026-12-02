#ifndef RCC_RT_EINSTEIN_H
#define RCC_RT_EINSTEIN_H

// Tatung Einstein TC-01 runtime for rcc's Z80 backend (--target=z80-einstein, --format=raw - see
// Z80LinkerFactory.cpp's own makeZ80EinsteinLinker() comment for why a program loaded by Xtal DOS
// needs no header at all, just a flat image based at $0100).
//
// The Einstein has real, documented hardware of its own - a TMS9129 VDP, an AY-3-8910 sound chip
// that also scans the keyboard matrix, a 1770-family floppy disk controller, and more - but the
// sources consulted while writing this runtime (Wikipedia, the cpcwiki/oldwiki Einstein pages, and
// the James Kingdom "tatung computers" page) give only the chip list, not a single port address,
// register layout, or interrupt-acknowledge sequence for any of them, and no Einstein emulator is
// available in this environment to derive or cross-check a candidate port map against. Shipping a
// guessed port number risks silently corrupting real hardware state for no real benefit (the same
// "no byte-identical reference to verify against" reasoning src/rt/sordm5/'s own header comment
// gives for the Sord M5's text/sound/printer gaps), so none of that hardware is touched here.
//
// What every source agrees on, independently and repeatedly (cpcwiki, oldwiki, computinghistory,
// and Wikipedia all describe it the same way), is that the Einstein's native disk operating system,
// Xtal DOS, is CP/M-compatible. That makes this runtime a CP/M 2.2 BDOS wrapper, the same shape as
// src/rt/kaypro/'s own (see that file's own header comment for the reasoning this one shares): every
// primitive below is one documented CP/M 2.2 BDOS call (`call 5`, function number in `C`), cross-
// checked against Digital Research's own CP/M 2.2 Interface Guide - the stable, documented ABI any
// CP/M-compatible BDOS implements the same way, unlike a machine-specific hardware port map.
//
// Every primitive stages its operands through the globals below (`rt_a`/`rt_e`/`rt_de`/`rt_hl`)
// immediately before the `asm { call 5 }` block - the same "no C expression names a specific
// register" reason src/rt/kaypro/kaypro.h's own header comment gives.
#define EINSTEIN_BDOS 5

// The real 36-byte CP/M File Control Block every file-oriented BDOS call below takes, laid out
// byte-for-byte per the CP/M 2.2 Interface Guide - see src/rt/kaypro/kaypro.h's own
// `struct kaypro_fcb` comment for which fields a caller sets versus BDOS sets.
struct einstein_fcb @packed {
    unsigned char drive;  // 0 = default, 1 = A, 2 = B, ...
    char name[8];
    char type[3];
    unsigned char ex;  // current extent
    unsigned char s1;  // reserved, BDOS-managed
    unsigned char s2;  // reserved, BDOS-managed
    unsigned char rc;  // record count in the current extent
    unsigned char al[16];  // allocation map, BDOS-managed
    unsigned char cr;  // current record, for sequential read/write
    unsigned char r0;
    unsigned char r1;
    unsigned char r2;  // r0-r2: 24-bit random record number
};

// --- Console I/O (BDOS 1, 2, 6, 7, 8, 9, 10, 11) --------------------------

// Blocking single-character console read (BDOS 1); echoes the character and returns its code.
char einstein_getc();
// Writes one character to the console (BDOS 2).
void einstein_putc(char c);
// Writes a NUL-terminated string via einstein_putc(), one character at a time; no newline
// translation or line wrapping beyond whatever the console itself does with raw CR/LF bytes.
void einstein_puts(char *s);
// Writes a '$'-terminated string directly via BDOS function 9 - faster than einstein_puts() for a
// string literal that is itself '$'-terminated, but writes nothing useful past the first '$'.
void einstein_print(char *s);
// Direct console I/O (BDOS 6). Pass 0xFF to poll for an input character with no wait/echo
// (returns 0 if none is waiting, else the character); pass any other byte to write it to the
// console (the return value is then meaningless).
unsigned char einstein_direct_io(unsigned char c);
// Returns the current logical I/O byte (BDOS 7), which records which physical device each of
// CP/M's four logical devices (CON/RDR/PUN/LST) is currently assigned to.
unsigned char einstein_get_iobyte();
// Sets the logical I/O byte (BDOS 8); see einstein_get_iobyte().
void einstein_set_iobyte(unsigned char b);
// Reads one character from the logical reader device (BDOS 3).
char einstein_reader_in();
// Writes one character to the logical punch device (BDOS 4).
void einstein_punch_out(char c);
// Writes one character to the logical list (printer) device (BDOS 5).
void einstein_list_out(char c);
// Buffered line input (BDOS 10). `buf[0]` must be set by the caller to the buffer's maximum
// character count before calling; BDOS sets `buf[1]` to the actual number of characters read and
// stores them starting at `buf[2]`, with no terminating NUL.
void einstein_read_line(unsigned char *buf);
// Console input status (BDOS 11): nonzero (0xFF) if a character is waiting, 0 if not.
unsigned char einstein_const();

// --- System (BDOS 0, 12) --------------------------------------------------

// System reset (BDOS 0): re-enters Xtal DOS exactly like `jp 0` (see
// Z80LinkerFactory.cpp's makeZ80EinsteinLinker()); never returns.
void einstein_warm_boot();
// Returns the BDOS version number (BDOS 12): the low byte is BCD (0x22 for CP/M 2.2), the high
// byte is 0 for a true CP/M system.
unsigned int einstein_version();

// --- Disk/file management (BDOS 13, 14, 24, 25, 27, 28, 29, 31, 32, 37) ---

// Resets the disk subsystem (BDOS 13): logs out every drive and selects drive A.
void einstein_reset_disk();
// Selects the current default disk drive (BDOS 14): 0 = A, 1 = B, ...
void einstein_select_disk(unsigned char drive);
// Returns the current default disk drive (BDOS 25): 0 = A, 1 = B, ...
unsigned char einstein_get_disk();
// Returns a bitmap of which drives are currently logged in (BDOS 24), bit 0 = drive A.
unsigned int einstein_get_login_vector();
// Returns the address of the allocation vector for the current drive (BDOS 27).
unsigned int einstein_get_alloc_addr();
// Marks the currently selected disk read-only until the next disk reset (BDOS 28).
void einstein_write_protect_disk();
// Returns a bitmap of which logged-in drives are software read-only (BDOS 29), bit 0 = drive A.
unsigned int einstein_get_readonly_vector();
// Returns the address of the Disk Parameter Block for the current drive (BDOS 31).
unsigned int einstein_get_dpb_addr();
// Returns the current user number (0-15) (BDOS 32 with E = 0xFF).
unsigned char einstein_get_user();
// Sets the current user number (0-15) (BDOS 32).
void einstein_set_user(unsigned char user);
// Resets only the drives whose bit is set in `drives` (bit 0 = drive A) without logging out the
// others (BDOS 37, a CP/M 2.2 addition over BDOS 13's reset-everything behavior).
void einstein_reset_drives(unsigned int drives);

// --- File operations (BDOS 15-23, 30, 33-36, 40) --------------------------

// Opens the file named in `fcb` (`drive`/`name`/`type` set by the caller); returns 0-3 on success,
// 0xFF if the file isn't found. On success, BDOS fills in the rest of `fcb`.
unsigned char einstein_open_file(struct einstein_fcb *fcb);
// Closes `fcb`, flushing any buffered directory updates; returns 0-3 on success, 0xFF on error.
unsigned char einstein_close_file(struct einstein_fcb *fcb);
// Finds the first directory entry matching `fcb` (`?` wildcards allowed in `name`/`type`); returns
// 0-3 with the match's directory code, or 0xFF if none match.
unsigned char einstein_search_first(struct einstein_fcb *fcb);
// Finds the next directory entry matching the pattern from the most recent einstein_search_first().
unsigned char einstein_search_next(struct einstein_fcb *fcb);
// Deletes every file matching `fcb`; returns 0-3 on success, 0xFF if none matched.
unsigned char einstein_delete_file(struct einstein_fcb *fcb);
// Reads the next 128-byte sequential record into the current DMA buffer (see einstein_set_dma());
// returns 0 on success, 1 on end-of-file.
unsigned char einstein_read_sequential(struct einstein_fcb *fcb);
// Writes the current DMA buffer as the next 128-byte sequential record; returns 0 on success,
// 1 or 2 if the disk is full.
unsigned char einstein_write_sequential(struct einstein_fcb *fcb);
// Creates and opens a new file named in `fcb`; returns 0-3 on success, 0xFF if the directory is
// full.
unsigned char einstein_make_file(struct einstein_fcb *fcb);
// Renames a file: `fcb`'s own `drive`/`name`/`type` (bytes 0-11) name the existing file, and the
// bytes that would ordinarily hold `ex`/`s1`/`s2`/`rc`/`al` (offset 16 onward) must instead hold
// the new `name`/`type`, per the CP/M 2.2 Interface Guide's own byte layout for this one call.
unsigned char einstein_rename_file(struct einstein_fcb *fcb);
// Sets the DMA (disk I/O buffer) address used by einstein_read_sequential()/
// einstein_write_sequential() and the random-access calls below; 0x0080 (the default command-line
// buffer) until changed.
void einstein_set_dma(unsigned char *addr);
// Sets `fcb`'s file attribute bits (the high bit of each `name`/`type` character); returns 0-3 on
// success, 0xFF on error.
unsigned char einstein_set_file_attributes(struct einstein_fcb *fcb);
// Reads the 128-byte record numbered by `fcb`'s own `r0`-`r2` into the current DMA buffer; returns
// 0 on success, 1 on end-of-file/unwritten record, 2 if `r0`-`r2` names an out-of-range record,
// 3/4 on other documented disk errors.
unsigned char einstein_read_random(struct einstein_fcb *fcb);
// Writes the current DMA buffer as the record numbered by `fcb`'s own `r0`-`r2`; same return
// codes as einstein_read_random(), plus 1/2 for disk-full.
unsigned char einstein_write_random(struct einstein_fcb *fcb);
// Same as einstein_write_random(), but zero-fills any data block it allocates for the first time,
// rather than leaving previously-deleted data in an unwritten part of the block.
unsigned char einstein_write_random_fill(struct einstein_fcb *fcb);
// Computes the open file's size in 128-byte records, returned in `fcb`'s own `r0`-`r2` (not a
// return value).
void einstein_file_size(struct einstein_fcb *fcb);
// Converts `fcb`'s current sequential position (`ex`/`cr`) into a random record number, stored
// back into `fcb`'s own `r0`-`r2` (not a return value) - lets a caller switch from sequential to
// random access partway through a file.
void einstein_set_random_record(struct einstein_fcb *fcb);

#endif
