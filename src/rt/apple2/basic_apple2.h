#ifndef RCC_RT_BASIC_APPLE2_H
#define RCC_RT_BASIC_APPLE2_H

// Apple ][ implementation of the runtime calls src/frontend/basic/
// BasicFrontend.cpp emits for PRINT and INPUT (see docs/basic-language.md),
// built on apple2.c. Link it alongside apple2.lib.

// PRINT: an integer in decimal, a NUL-terminated string, the `,` separator
// and the end-of-statement newline. `,` follows Applesoft: from a cursor
// column (CH) below 24 it moves CH to the next multiple of 16, otherwise it
// starts a new line.
void __basic_print_int(int v);
void __basic_print_str(char *s);
void __basic_print_tab();
void __basic_print_newline();

// INPUT: each call reads a fresh line with the Monitor's GETLN1 (no prompt
// character - the program's own INPUT prompt string is printed first).
// __basic_input_int() parses optional blanks, an optional sign and decimal
// digits, stopping at the first other character (0 if there are none).
// __basic_input_str() returns the line's address as an int, NUL-terminated
// with bit 7 cleared and truncated to 63 characters, in one of four rotating
// buffers: a string stays valid until four more string INPUTs.
int __basic_input_int();
int __basic_input_str();

#endif
