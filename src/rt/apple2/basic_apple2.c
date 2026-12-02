#include "basic_apple2.h"

#include "apple2.h"

void __basic_print_int(int v) {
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

void __basic_print_str(char *s) { a2_puts(s); }

void __basic_print_tab() {
    unsigned char col;
    col = a2_cursor_col();
    if (col >= 24) {
        a2_crout();
    } else {
        a2_htab((col + 16) & 240);
    }
}

void __basic_print_newline() { a2_crout(); }

int __basic_input_int() {
    unsigned char i;
    unsigned char c;
    int v;
    int negative;
    a2_getln1();
    i = 0;
    while (a2_getln_char(i) == ' ') i = i + 1;
    negative = 0;
    c = a2_getln_char(i);
    if (c == '-' || c == '+') {
        negative = c == '-';
        i = i + 1;
    }
    v = 0;
    c = a2_getln_char(i);
    while (c >= '0' && c <= '9') {
        v = v * 10 + (c - '0');
        i = i + 1;
        c = a2_getln_char(i);
    }
    if (negative) return -v;
    return v;
}

unsigned char basic_input_bufs[256];
unsigned char basic_input_next;

int __basic_input_str() {
    int base;
    unsigned char i;
    unsigned char c;
    a2_getln1();
    base = basic_input_next * 64;
    basic_input_next = (basic_input_next + 1) & 3;
    i = 0;
    c = a2_getln_char(0);
    while (c != 13 && i < 63) {
        basic_input_bufs[base + i] = c;
        i = i + 1;
        c = a2_getln_char(i);
    }
    basic_input_bufs[base + i] = 0;
    return a2_addr(&basic_input_bufs[base]);
}
