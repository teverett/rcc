#ifndef RCC_RT_MSDOS_H
#define RCC_RT_MSDOS_H

// MS-DOS runtime library for rcc's `--target=8086-dos` backend.
//
// Calls DOS directly via `INT 21h` (function numbers and register conventions
// from Ralf Brown's Interrupt List). Everything here is a DOS 2.0 service
// unless noted, and uses the handle-based calls rather than the FCB ones.
//
// Every value staged between C and an `asm { }` block goes through a global,
// never a local/parameter: only a global has a fixed address an asm block's
// literal text can name. Inside asm, `[g_name]` is a memory reference and a
// bare `g_name` is the global's address as an immediate (used to point DOS at
// a fixed buffer). None of these wrappers are reentrant, since they share the
// same staging globals.
//
// Functions returning `int` status return a non-negative result on success
// and a negated DOS error code (`-AX`) on failure - check `< 0`, not `== 0`,
// since legitimate results (and handle 0) can themselves be 0.
//
// A `.com` program runs with CS = DS = ES = SS = its PSP segment. A far
// address elsewhere in memory is passed as a separate segment and offset
// (`unsigned int` each) and read or written with dos_far_peek()/
// dos_far_poke()/dos_far_read()/dos_far_write().
//
// Not provided:
// - The FCB functions (0Fh-28h and 29h): superseded by the handle functions
//   from DOS 2.0 on, which this library uses throughout.
// - 31h (terminate and stay resident): a resident C program can't be reached
//   afterwards, since an rcc function returns with `ret` and can't be an
//   interrupt handler.
// - 38h (country information): its buffer layout differs between DOS 2.x and
//   3.0+, so there is no single documented structure to decode.
// - 4Bh/01h and 03h (load without executing, load overlay): they leave the
//   loaded image in another segment with no way to call into it from C.
// - Services from DOS 3.0 on (5Ah-5Ch, 62h, 65h and later).
//
// Include this file directly (`#include "msdos.c"`) for a single-file
// `--format=raw` build, or compile msdos.c on its own and `--link` it
// against a separately-compiled program (`--format=coff`/`elf`/`aout`).

// ---- Console and character devices ----

// Writes one character via INT 21h/02h.
void dos_putchar(unsigned char c);
// Writes a NUL-terminated string one character at a time via dos_putchar().
// '\n' is sent as-is; send "\r\n" for a new line.
void dos_puts(char *s);
// Writes a NUL-terminated string in one INT 21h/09h call. 09h stops at '$',
// so a '$' inside `s` ends the output there, and only the first 255
// characters are written (they are staged through the shared I/O buffer).
void dos_print(char *s);
// Reads one character via INT 21h/01h, echoed to the console by DOS.
unsigned char dos_getchar();
// Reads one character without echo via INT 21h/08h (Ctrl-C is checked).
unsigned char dos_getch();
// Reads one character without echo via INT 21h/07h (Ctrl-C is not checked).
unsigned char dos_getch_raw();
// Reads a line into `buf` (NUL-terminated, the trailing CR dropped) via
// INT 21h/0Ah, at most `maxlen` characters (not counting the NUL) - `buf`
// must be at least `maxlen + 1` bytes. Returns the number of characters read.
unsigned char dos_gets(char *buf, unsigned char maxlen);
// Nonzero if a character is waiting on standard input, via INT 21h/0Bh.
// Doesn't block and doesn't consume the character.
unsigned char dos_kbhit();
// INT 21h/06h with DL = FFh: the next character from standard input without
// waiting, echo or Ctrl-C check, or -1 if none is ready.
int dos_direct_input();
// INT 21h/06h output: writes `c` with no Ctrl-C check. `c` must not be 255
// (06h treats DL = FFh as an input request).
void dos_direct_output(unsigned char c);
// Discards any characters waiting on standard input, via INT 21h/0Ch.
void dos_flush_input();
// Reads one character from AUX (the first serial port) via INT 21h/03h.
// Waits until one arrives.
unsigned char dos_aux_getchar();
// Writes one character to AUX via INT 21h/04h.
void dos_aux_putchar(unsigned char c);
// Writes one character to PRN (the first printer) via INT 21h/05h.
void dos_printer_putchar(unsigned char c);

// ---- Shared I/O buffer ----

// Byte `i` of the 256-byte buffer dos_read()/dos_write() transfer through.
unsigned char dos_buf_get(unsigned char i);
void dos_buf_set(unsigned char i, unsigned char value);

// ---- Files ----
// Paths are copied into a 127-character staging buffer; longer paths are
// truncated.

// Creates (truncating if it exists) `path` with attribute byte `attrs`
// (DOS_ATTR_*, 0 = normal) via INT 21h/3Ch. Returns the handle.
int dos_create(char *path, int attrs);
// Opens `path` via INT 21h/3Dh; `mode` is 0 (read), 1 (write) or 2
// (read/write). Returns the handle.
int dos_open(char *path, unsigned char mode);
// Closes `handle` via INT 21h/3Eh. Returns 0.
int dos_close(int handle);
// Reads up to `count` bytes (at most 255) from `handle` into the shared
// buffer via INT 21h/3Fh. Returns the number of bytes read (0 at EOF).
int dos_read(int handle, unsigned char count);
// Writes the first `count` bytes (at most 255) of the shared buffer to
// `handle` via INT 21h/40h. Returns the number of bytes written.
int dos_write(int handle, unsigned char count);
// Deletes `path` via INT 21h/41h. Returns 0.
int dos_delete(char *path);
// Renames `oldpath` to `newpath` via INT 21h/56h. Returns 0.
int dos_rename(char *oldpath, char *newpath);
// Moves `handle`'s file pointer via INT 21h/42h with a 16-bit offset (high
// word 0): `method` is 0 (from the start), 1 (from the current position) or
// 2 (from the end). Returns the new position's low 16 bits.
int dos_seek(int handle, int offset, unsigned char method);
// INT 21h/42h with a full 32-bit offset. Returns the new 32-bit position, or
// a negated DOS error code.
long dos_seek_long(int handle, long offset, unsigned char method);

#define DOS_ATTR_READONLY 1
#define DOS_ATTR_HIDDEN 2
#define DOS_ATTR_SYSTEM 4
#define DOS_ATTR_VOLUME 8
#define DOS_ATTR_DIRECTORY 16
#define DOS_ATTR_ARCHIVE 32

// `path`'s attribute byte via INT 21h/43h AL=0.
int dos_get_attr(char *path);
// Sets `path`'s attribute byte via INT 21h/43h AL=1. Returns 0.
int dos_set_attr(char *path, int attrs);

// Reads `handle`'s last-write time and date via INT 21h/57h AL=0 into
// dos_ftime_time()/dos_ftime_date(). Returns 0.
int dos_get_ftime(int handle);
// Sets `handle`'s last-write time and date via INT 21h/57h AL=1. Returns 0.
int dos_set_ftime(int handle, unsigned int time, unsigned int date);
// The values dos_get_ftime() read, in DOS's packed formats:
// time = hour << 11 | minute << 5 | second / 2;
// date = (year - 1980) << 9 | month << 5 | day.
unsigned int dos_ftime_time();
unsigned int dos_ftime_date();

// Duplicates `handle` via INT 21h/45h. Returns the new handle.
int dos_dup(int handle);
// Makes `newhandle` refer to the same file as `handle` via INT 21h/46h,
// closing `newhandle` first if it was open. Returns 0.
int dos_dup2(int handle, int newhandle);
// Reads `handle`'s device information word via INT 21h/44h AL=0 into
// dos_ioctl_info(). Returns 0.
int dos_ioctl_get_info(int handle);
// The word dos_ioctl_get_info() read: bit 7 set means a character device
// (bit 0 = standard input, bit 1 = standard output); clear means a disk file
// (bits 0-5 = drive number).
unsigned int dos_ioctl_info();

// ---- Directory search ----
// The DTA is set to an internal 43-byte buffer before every search, so the
// command tail in the PSP (the default DTA) is never overwritten.

// Finds the first entry matching `spec` (wildcards allowed) via
// INT 21h/4Eh. `attrs` adds hidden/system/directory/volume entries to the
// search (DOS_ATTR_*). Returns 0.
int dos_find_first(char *spec, int attrs);
// Finds the next match for the last dos_find_first() via INT 21h/4Fh.
// Returns 0, or -18 (no more files) when the search is done.
int dos_find_next();
// The entry the last successful search found. dos_find_name() copies its
// name (8.3, at most 12 characters plus the NUL) into `buf`, which must be
// at least 13 bytes.
void dos_find_name(char *buf);
unsigned char dos_find_attr();
unsigned int dos_find_time();
unsigned int dos_find_date();
long dos_find_size();

// ---- Directories and drives ----

// Creates directory `path` via INT 21h/39h. Returns 0.
int dos_mkdir(char *path);
// Removes empty directory `path` via INT 21h/3Ah. Returns 0.
int dos_rmdir(char *path);
// Changes the current directory via INT 21h/3Bh. Returns 0.
int dos_chdir(char *path);
// Copies the current directory of `drive` (0 = default, 1 = A, ...) into
// `buf` via INT 21h/47h - without the drive letter or leading backslash,
// so the root is "". `buf` must be at least 64 bytes. Returns 0.
int dos_getcwd(unsigned char drive, char *buf);
// The default drive via INT 21h/19h (0 = A, 1 = B, ...).
unsigned char dos_get_drive();
// Selects the default drive (0 = A, ...) via INT 21h/0Eh. Returns the number
// of logical drive letters.
unsigned char dos_set_drive(unsigned char drive);
// Flushes all file buffers to disk via INT 21h/0Dh.
void dos_disk_reset();
// Reads `drive`'s geometry and free space (0 = default, 1 = A, ...) via
// INT 21h/36h into the accessors below. Returns 0, or -15 for an invalid
// drive.
int dos_disk_free(unsigned char drive);
unsigned int dos_disk_sectors_per_cluster();
unsigned int dos_disk_free_clusters();
unsigned int dos_disk_bytes_per_sector();
unsigned int dos_disk_total_clusters();

// ---- Date and time ----
// Each getter makes its own INT 21h call, so two calls can straddle a
// change of second or day.
int dos_date_year();                 // 1980-2099, INT 21h/2Ah
unsigned char dos_date_month();      // 1-12
unsigned char dos_date_day();        // 1-31
unsigned char dos_date_weekday();    // 0 (Sunday) - 6 (Saturday)
unsigned char dos_time_hour();       // 0-23, INT 21h/2Ch
unsigned char dos_time_minute();     // 0-59
unsigned char dos_time_second();     // 0-59
unsigned char dos_time_hundredths(); // 0-99
// Set the system date/time via INT 21h/2Bh and 2Dh. Return 0, or -1 if DOS
// rejected the value.
int dos_set_date(int year, unsigned char month, unsigned char day);
int dos_set_time(unsigned char hour, unsigned char minute, unsigned char second, unsigned char hundredths);

// ---- System ----

// DOS's version via INT 21h/30h (major is 0 on DOS 1.x).
unsigned char dos_version_major();
unsigned char dos_version_minor();
// Ctrl-Break checking (INT 21h/33h): 0 = only during console I/O, 1 = on
// every DOS call.
unsigned char dos_get_break();
void dos_set_break(unsigned char on);
// Write verification (INT 21h/54h and 2Eh): 0 = off, 1 = on.
unsigned char dos_get_verify();
void dos_set_verify(unsigned char on);
// Reads interrupt vector `n` via INT 21h/35h into dos_vector_segment()/
// dos_vector_offset().
void dos_get_vector(unsigned char n);
unsigned int dos_vector_segment();
unsigned int dos_vector_offset();
// Points interrupt vector `n` at `seg:off` via INT 21h/25h.
void dos_set_vector(unsigned char n, unsigned int seg, unsigned int off);

// ---- Process ----

// Terminates the program via INT 21h/4Ch with `code` as its exit code
// (a batch file's ERRORLEVEL). Never returns.
void dos_exit(unsigned char code);
// The command tail, read from the PSP at 0x80/0x81: dos_cmdline_len() is its
// length (the leading space counts, the trailing CR doesn't), and
// dos_cmdline_char(i) is byte `i` of it.
unsigned char dos_cmdline_len();
unsigned char dos_cmdline_char(unsigned char i);
// Runs program `path` (with extension) via INT 21h/4Bh AL=0, with `args` as
// its command tail (at most 125 characters) and a copy of this program's
// environment. Shrinks this program's memory block first (see
// dos_shrink_program()). Returns 0 once the child has exited.
int dos_exec(char *path, char *args);
// The child's exit code (AL) and termination type (AH: 0 = normal,
// 1 = Ctrl-C, 2 = critical error, 3 = TSR) from the last successful
// dos_exec(), read with INT 21h/4Dh.
unsigned char dos_exec_exit_code();
unsigned char dos_exec_exit_type();

// ---- Memory ----
// DOS gives a `.com` program all free memory at load time, so its block has
// to shrink before dos_alloc() or dos_exec() can find any.

// The program's own segment (its PSP segment, = CS = DS).
unsigned int dos_cs();
// Resizes the program's memory block to the 64KB (4096 paragraphs) its one
// segment occupies, via INT 21h/4Ah. Returns 0.
int dos_shrink_program();
// Allocates `paragraphs` 16-byte paragraphs via INT 21h/48h, calling
// dos_shrink_program() first. Returns the block's segment, or 0 on failure,
// with the error in dos_mem_error() and the largest free block in
// dos_mem_largest().
unsigned int dos_alloc(unsigned int paragraphs);
// Frees a block dos_alloc() returned, via INT 21h/49h. Returns 0.
int dos_free(unsigned int seg);
// Resizes a block to `paragraphs` via INT 21h/4Ah. Returns 0; on failure
// dos_mem_largest() is the most it can grow to.
int dos_resize(unsigned int seg, unsigned int paragraphs);
int dos_mem_error();
unsigned int dos_mem_largest();

// Byte/word access to `seg:off`.
unsigned char dos_far_peek(unsigned int seg, unsigned int off);
unsigned int dos_far_peekw(unsigned int seg, unsigned int off);
void dos_far_poke(unsigned int seg, unsigned int off, unsigned char value);
void dos_far_pokew(unsigned int seg, unsigned int off, unsigned int value);
// Copies `count` bytes from `seg:off` to `dst`, or from `src` to `seg:off`.
void dos_far_read(char *dst, unsigned int seg, unsigned int off, unsigned int count);
void dos_far_write(unsigned int seg, unsigned int off, char *src, unsigned int count);

// ---- Environment ----

// The environment block's segment, from the PSP word at 0x2C.
unsigned int dos_env_segment();
// Copies the value of environment variable `name` (case-sensitive; DOS's
// SET command stores names in upper case) into `buf`, at most `maxlen`
// characters plus a NUL. Returns the value's copied length, or -1 if the
// variable isn't set.
int dos_getenv(char *name, char *buf, int maxlen);

#endif
