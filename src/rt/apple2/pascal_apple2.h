#ifndef RCC_RT_PASCAL_APPLE2_H
#define RCC_RT_PASCAL_APPLE2_H

// Apple ][ implementation of the runtime calls src/frontend/pascal/
// PascalFrontend.cpp emits for write/writeln and read/readln (see
// docs/pascal-language.md), built on apple2.c. Link it alongside
// apple2.lib.

void __pascal_write_int(int v);
void __pascal_write_char(int c);
void __pascal_write_str(char *s);
void __pascal_write_newline();

// read/readln take their input from one line at a time, read with the
// Monitor's GETLN1 when the current line is used up. __pascal_read_char()
// returns the next character (bit 7 cleared), and a blank at the end of a
// line, as standard Pascal's eoln does. __pascal_read_int() skips blanks and
// line ends, then reads an optional sign and decimal digits, leaving the
// first other character for the next read. PascalFrontend.cpp lowers readln
// the same way as read, so the rest of a line isn't discarded.
int __pascal_read_int();
int __pascal_read_char();

#endif
