#include "pascal_apple2.h"

#include "apple2.h"

void __pascal_write_int(int v) {
    char digits[6];  // 6502's int is 16-bit - "-32768" is 6 characters.
    int count;
    int n;
    if (v < 0) {
        a2_cout('-');
        n = -v;
    } else {
        n = v;
    }
    count = 0;
    if (n == 0) {
        digits[0] = '0';
        count = 1;
    } else {
        while (n > 0) {
            digits[count] = (n % 10) + '0';
            n = n / 10;
            count = count + 1;
        }
    }
    while (count > 0) {
        count = count - 1;
        a2_cout(digits[count]);
    }
}

// An implicit int -> unsigned char conversion rather than a cast: rcc warns
// on an explicit narrowing cast, and every char value fits a byte.
void __pascal_write_char(int c) { a2_cout(c); }

void __pascal_write_str(char *s) { a2_puts(s); }

void __pascal_write_newline() { a2_crout(); }

// Position of the next unread character in GETLN's buffer; 255 means no
// line has been read yet or the last one is used up.
unsigned char pascal_pos = 255;

// The next character of the input, without consuming it; 13 at a line end.
unsigned char pascal_peek() {
    if (pascal_pos == 255) {
        a2_getln1();
        pascal_pos = 0;
    }
    return a2_getln_char(pascal_pos);
}

void pascal_advance() {
    if (a2_getln_char(pascal_pos) == 13) {
        pascal_pos = 255;
    } else {
        pascal_pos = pascal_pos + 1;
    }
}

int __pascal_read_char() {
    unsigned char c;
    c = pascal_peek();
    pascal_advance();
    if (c == 13) return ' ';
    return c;
}

int __pascal_read_int() {
    unsigned char c;
    int v;
    int negative;
    c = pascal_peek();
    while (c == ' ' || c == 13) {
        pascal_advance();
        c = pascal_peek();
    }
    negative = 0;
    if (c == '-' || c == '+') {
        negative = c == '-';
        pascal_advance();
        c = pascal_peek();
    }
    v = 0;
    while (c >= '0' && c <= '9') {
        v = v * 10 + (c - '0');
        pascal_advance();
        c = pascal_peek();
    }
    if (negative) return -v;
    return v;
}
