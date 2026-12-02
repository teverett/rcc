#include "apple2.h"

unsigned char rt_a;
unsigned char rt_x;
unsigned char rt_y;

int a2_addr(unsigned char *p) {
    unsigned int u;
    u = (unsigned int)p;
    return u;
}

// --- Text output and input -------------------------------------------------

void a2_cout(unsigned char c) {
    rt_a = c | 128;
    asm {
        lda g_rt_a
        jsr 65005  ; COUT, $FDED
    }
}

void a2_puts(char *s) {
    int i;
    i = 0;
    while (s[i] != 0) {
        a2_cout(s[i]);
        i = i + 1;
    }
}

void a2_crout() {
    asm {
        jsr 64910  ; CROUT, $FD8E
    }
}

void a2_crout1() {
    asm {
        jsr 64907  ; CROUT1, $FD8B
    }
}

void a2_cout1(unsigned char c) {
    rt_a = c | 128;
    asm {
        lda g_rt_a
        jsr 65008  ; COUT1, $FDF0
    }
}

void a2_prbyte(unsigned char b) {
    rt_a = b;
    asm {
        lda g_rt_a
        jsr 64986  ; PRBYTE, $FDDA
    }
}

void a2_prhex(unsigned char n) {
    rt_a = n;
    asm {
        lda g_rt_a
        jsr 64995  ; PRHEX, $FDE3
    }
}

void a2_prntax(int v) {
    rt_a = (v >> 8) & 255;
    rt_x = v & 255;
    asm {
        ldx g_rt_x
        lda g_rt_a
        jsr 63809  ; PRNTAX, $F941
    }
}

void a2_prblnk() {
    asm {
        jsr 63816  ; PRBLNK, $F948
    }
}

void a2_prbl2(unsigned char n) {
    rt_x = n;
    asm {
        ldx g_rt_x
        jsr 63818  ; PRBL2, $F94A
    }
}

void a2_prerr() {
    asm {
        jsr 65325  ; PRERR, $FF2D
    }
}

void a2_bell() {
    asm {
        jsr 65338  ; BELL, $FF3A
    }
}

unsigned char a2_rdkey() {
    asm {
        jsr 64780  ; RDKEY, $FD0C
        sta g_rt_a
    }
    return rt_a;
}

unsigned char a2_rdchar() {
    asm {
        jsr 64821  ; RDCHAR, $FD35
        sta g_rt_a
    }
    return rt_a;
}

void a2_set_prompt(unsigned char c) {
    rt_a = c | 128;
    asm {
        lda g_rt_a
        sta 51  ; PROMPT, $33
    }
}

unsigned char a2_keyin() {
    asm {
        ldy 36      ; CH, $24
        ldaind 40   ; (BASL),Y - the character under the cursor
        jsr 64795   ; KEYIN, $FD1B
        sta g_rt_a
    }
    return rt_a;
}

// GETLN's buffer ($200-$2FF) is also the bottom page of rcc's frame stack
// (M6502Codegen.h's frameStackBase()), so every GETLN call is bracketed by
// a2_page2_save() and a2_page2_restore(): the page is saved before the
// call, and afterwards the line is copied to a2_line and the page put back.
// Neither has a frame of its own, and a2_page2_restore() is pure asm, so
// nothing writes to page 2 between GETLN returning and the line being copied
// out.
unsigned char a2_page2[256];
unsigned char a2_line[256];
// The address of a2_page2[255]: `ldai_hi g_a2_page2+255` would lose the
// low byte's carry under separate compilation (see docs/known-bugs.md).
int a2_page2_end;

void a2_page2_save() {
    a2_page2_end = a2_addr(&a2_page2[255]);
    asm {
        ldai 0
        sta 60  ; A1L
        ldai 2
        sta 61  ; A1H: from $0200
        ldai 255
        sta 62  ; A2L
        ldai 2
        sta 63  ; A2H: to $02FF
        ldai g_a2_page2
        sta 66  ; A4L
        ldai_hi g_a2_page2
        sta 67  ; A4H
        ldyi 0
        jsr 65068  ; MOVE, $FE2C
    }
}

void a2_page2_restore() {
    asm {
        ldai 0
        sta 60
        ldai 2
        sta 61
        ldai 255
        sta 62
        ldai 2
        sta 63
        ldai g_a2_line
        sta 66
        ldai_hi g_a2_line
        sta 67
        ldyi 0
        jsr 65068  ; MOVE $0200-$02FF -> a2_line
        ldai g_a2_page2
        sta 60
        ldai_hi g_a2_page2
        sta 61
        lda g_a2_page2_end
        sta 62
        lda g_a2_page2_end+1
        sta 63
        ldai 0
        sta 66
        ldai 2
        sta 67
        ldyi 0
        jsr 65068  ; MOVE a2_page2 -> $0200-$02FF
    }
}

void a2_getln() {
    a2_page2_save();
    asm {
        jsr 64874  ; GETLN, $FD6A
    }
    a2_page2_restore();
}

void a2_getlnz() {
    a2_page2_save();
    asm {
        jsr 64871  ; GETLNZ, $FD67
    }
    a2_page2_restore();
}

void a2_getln1() {
    a2_page2_save();
    asm {
        jsr 64879  ; GETLN1, $FD6F
    }
    a2_page2_restore();
}

unsigned char a2_getln_char(unsigned char i) {
    return a2_line[i] & 127;
}

// --- Text screen, cursor and window ----------------------------------------

void a2_home() {
    asm {
        jsr 64600  ; HOME, $FC58
    }
}

void a2_init() {
    asm {
        jsr 64303  ; INIT, $FB2F
    }
}

void a2_vtab(unsigned char row) {
    rt_a = row;
    asm {
        lda g_rt_a
        jsr 64347  ; TABV, $FB5B
    }
}

void a2_htab(unsigned char col) {
    rt_a = col;
    asm {
        lda g_rt_a
        sta 36  ; CH, $24
    }
}

void a2_gotoxy(unsigned char col, unsigned char row) {
    a2_htab(col);
    a2_vtab(row);
}

unsigned char a2_cursor_col() {
    asm {
        lda 36  ; CH, $24
        sta g_rt_a
    }
    return rt_a;
}

unsigned char a2_cursor_row() {
    asm {
        lda 37  ; CV, $25
        sta g_rt_a
    }
    return rt_a;
}

void a2_setwnd(unsigned char left, unsigned char width, unsigned char top, unsigned char bottom) {
    rt_a = left;
    asm {
        lda g_rt_a
        sta 32  ; WNDLFT, $20
    }
    rt_a = width;
    asm {
        lda g_rt_a
        sta 33  ; WNDWDTH, $21
    }
    rt_a = bottom;
    asm {
        lda g_rt_a
        sta 35  ; WNDBTM, $23
    }
    rt_a = top;
    asm {
        lda g_rt_a
        sta 34  ; WNDTOP, $22
    }
    a2_vtab(top);
}

void a2_clreol() {
    asm {
        jsr 64668  ; CLREOL, $FC9C
    }
}

void a2_clreop() {
    asm {
        jsr 64578  ; CLREOP, $FC42
    }
}

void a2_scroll() {
    asm {
        jsr 64624  ; SCROLL, $FC70
    }
}

void a2_setinv() {
    asm {
        jsr 65152  ; SETINV, $FE80
    }
}

void a2_setnorm() {
    asm {
        jsr 65156  ; SETNORM, $FE84
    }
}

void a2_settxt() {
    asm {
        jsr 64313  ; SETTXT, $FB39
    }
}

void a2_setgr() {
    asm {
        jsr 64320  ; SETGR, $FB40
    }
}

// --- I/O hooks --------------------------------------------------------------

void a2_setkbd() {
    asm {
        jsr 65161  ; SETKBD, $FE89
    }
}

void a2_inport(unsigned char slot) {
    rt_a = slot;
    asm {
        lda g_rt_a
        jsr 65163  ; INPORT, $FE8B
    }
}

void a2_setvid() {
    asm {
        jsr 65171  ; SETVID, $FE93
    }
}

void a2_outport(unsigned char slot) {
    rt_a = slot;
    asm {
        lda g_rt_a
        jsr 65173  ; OUTPORT, $FE95
    }
}

// --- Memory, cassette and the Monitor ---------------------------------------

// Stores `from` into A1 ($3C/$3D) and `to` into A2 ($3E/$3F).
void a2_stage_a1_a2(int from, int to) {
    rt_a = from & 255;
    asm {
        lda g_rt_a
        sta 60  ; A1L, $3C
    }
    rt_a = (from >> 8) & 255;
    asm {
        lda g_rt_a
        sta 61  ; A1H, $3D
    }
    rt_a = to & 255;
    asm {
        lda g_rt_a
        sta 62  ; A2L, $3E
    }
    rt_a = (to >> 8) & 255;
    asm {
        lda g_rt_a
        sta 63  ; A2H, $3F
    }
}

// Stores `dest` into A4 ($42/$43).
void a2_stage_a4(int dest) {
    rt_a = dest & 255;
    asm {
        lda g_rt_a
        sta 66  ; A4L, $42
    }
    rt_a = (dest >> 8) & 255;
    asm {
        lda g_rt_a
        sta 67  ; A4H, $43
    }
}

void a2_move(int from, int to, int dest) {
    a2_stage_a1_a2(from, to);
    a2_stage_a4(dest);
    asm {
        ldyi 0     ; MOVE indexes (A1L),Y and (A4L),Y
        jsr 65068  ; MOVE, $FE2C
    }
}

void a2_verify(int from, int to, int dest) {
    a2_stage_a1_a2(from, to);
    a2_stage_a4(dest);
    asm {
        ldyi 0
        jsr 65078  ; VFY, $FE36
    }
}

void a2_cassette_write(int from, int to) {
    a2_stage_a1_a2(from, to);
    asm {
        jsr 65229  ; WRITE, $FECD
    }
}

void a2_cassette_read(int from, int to) {
    a2_stage_a1_a2(from, to);
    asm {
        jsr 65277  ; READ, $FEFD
    }
}

void a2_monitor() {
    asm {
        jsr 65385  ; MONZ, $FF69
    }
}

// --- Keyboard, game port, speaker and annunciators --------------------------

unsigned char a2_kbd() {
    asm {
        lda 49152  ; KBD, $C000
        sta g_rt_a
    }
    return rt_a;
}

unsigned char a2_kbhit() {
    return a2_kbd() & 128;
}

void a2_kbd_strobe() {
    asm {
        lda 49168  ; KBDSTRB, $C010
    }
}

unsigned char a2_button(unsigned char n) {
    rt_a = 0;
    if (n == 0) {
        asm {
            lda 49249  ; BUTN0, $C061
            sta g_rt_a
        }
    } else if (n == 1) {
        asm {
            lda 49250  ; BUTN1, $C062
            sta g_rt_a
        }
    } else if (n == 2) {
        asm {
            lda 49251  ; BUTN2, $C063
            sta g_rt_a
        }
    }
    return rt_a & 128;
}

unsigned char a2_pread(unsigned char n) {
    rt_x = n;
    asm {
        ldx g_rt_x
        jsr 64286  ; PREAD, $FB1E
        sty g_rt_a
    }
    return rt_a;
}

void a2_annunciator(unsigned char n, unsigned char on) {
    if (n == 0) {
        if (on) {
            asm {
                lda 49241  ; AN0 on, $C059
            }
        } else {
            asm {
                lda 49240  ; AN0 off, $C058
            }
        }
    } else if (n == 1) {
        if (on) {
            asm {
                lda 49243  ; AN1 on, $C05B
            }
        } else {
            asm {
                lda 49242  ; AN1 off, $C05A
            }
        }
    } else if (n == 2) {
        if (on) {
            asm {
                lda 49245  ; AN2 on, $C05D
            }
        } else {
            asm {
                lda 49244  ; AN2 off, $C05C
            }
        }
    } else if (n == 3) {
        if (on) {
            asm {
                lda 49247  ; AN3 on, $C05F
            }
        } else {
            asm {
                lda 49246  ; AN3 off, $C05E
            }
        }
    }
}

void a2_click() {
    asm {
        lda 49200  ; SPKR, $C030
    }
}

void a2_tone(unsigned char cycles, unsigned char halfPeriod) {
    unsigned char i;
    i = 0;
    while (i < cycles) {
        a2_click();
        a2_wait(halfPeriod);
        i = i + 1;
    }
}

void a2_wait(unsigned char n) {
    rt_a = n;
    asm {
        lda g_rt_a
        jsr 64680  ; WAIT, $FCA8
    }
}

// --- Display soft switches --------------------------------------------------

void a2_sw_graphics() {
    asm {
        lda 49232  ; TXTCLR, $C050
    }
}

void a2_sw_text() {
    asm {
        lda 49233  ; TXTSET, $C051
    }
}

void a2_sw_fullscreen() {
    asm {
        lda 49234  ; MIXCLR, $C052
    }
}

void a2_sw_mixed() {
    asm {
        lda 49235  ; MIXSET, $C053
    }
}

void a2_sw_page1() {
    asm {
        lda 49236  ; TXTPAGE1, $C054
    }
}

void a2_sw_page2() {
    asm {
        lda 49237  ; TXTPAGE2, $C055
    }
}

void a2_sw_lores() {
    asm {
        lda 49238  ; LORES, $C056
    }
}

void a2_sw_hires() {
    asm {
        lda 49239  ; HIRES, $C057
    }
}

// --- Lo-res graphics ----------------------------------------------------------

void a2_grclrscr() {
    asm {
        jsr 63538  ; CLRSCR, $F832
    }
}

void a2_clrtop() {
    asm {
        jsr 63542  ; CLRTOP, $F836
    }
}

void a2_color(unsigned char c) {
    rt_a = c;
    asm {
        lda g_rt_a
        jsr 63588  ; SETCOL, $F864
    }
}

void a2_nextcol() {
    asm {
        jsr 63583  ; NEXTCOL, $F85F
    }
}

void a2_plot(unsigned char x, unsigned char y) {
    rt_y = x;
    rt_a = y;
    asm {
        ldy g_rt_y
        lda g_rt_a
        jsr 63488  ; PLOT, $F800
    }
}

void a2_hline(unsigned char x1, unsigned char x2, unsigned char y) {
    rt_y = x1;
    rt_x = x2;
    rt_a = y;
    asm {
        lda g_rt_x
        sta 44  ; H2, $2C
        ldy g_rt_y
        lda g_rt_a
        jsr 63513  ; HLINE, $F819
    }
}

void a2_vline(unsigned char x, unsigned char y1, unsigned char y2) {
    rt_y = x;
    rt_x = y2;
    rt_a = y1;
    asm {
        lda g_rt_x
        sta 45  ; V2, $2D
        ldy g_rt_y
        lda g_rt_a
        jsr 63528  ; VLINE, $F828
    }
}

unsigned char a2_scrn(unsigned char x, unsigned char y) {
    rt_y = x;
    rt_a = y;
    asm {
        ldy g_rt_y
        lda g_rt_a
        jsr 63601  ; SCRN, $F871
        sta g_rt_a
    }
    return rt_a;
}

// --- Hi-res graphics ----------------------------------------------------------

void a2_hgr() {
    asm {
        jsr 62434  ; HGR, $F3E2
    }
}

void a2_hgr2() {
    asm {
        jsr 62424  ; HGR2, $F3D8
    }
}

void a2_hclr() {
    asm {
        jsr 62450  ; clear to black, $F3F2
    }
}

void a2_hbkgnd() {
    asm {
        jsr 62454  ; BKGND, $F3F6
    }
}

// Applesoft's COLORTBL ($F6F6): the HGR_COLOR bit pattern for HCOLOR=0-7.
unsigned char a2_hcolor_table[8] = {0, 42, 85, 127, 128, 170, 213, 255};

void a2_hcolor(unsigned char c) {
    rt_a = a2_hcolor_table[c & 7];
    asm {
        lda g_rt_a
        sta 228  ; HGR_COLOR, $E4
    }
}

void a2_hposn(int x, unsigned char y) {
    rt_x = x & 255;
    rt_y = (x >> 8) & 255;
    rt_a = y;
    asm {
        ldx g_rt_x
        ldy g_rt_y
        lda g_rt_a
        jsr 62481  ; HPOSN, $F411
    }
}

void a2_hplot(int x, unsigned char y) {
    rt_x = x & 255;
    rt_y = (x >> 8) & 255;
    rt_a = y;
    asm {
        ldx g_rt_x
        ldy g_rt_y
        lda g_rt_a
        jsr 62551  ; HPLOT0, $F457
    }
}

void a2_hlineto(int x, unsigned char y) {
    rt_a = x & 255;
    rt_x = (x >> 8) & 255;
    rt_y = y;
    asm {
        ldx g_rt_x
        ldy g_rt_y
        lda g_rt_a
        jsr 62778  ; HGLIN, $F53A
    }
}

void a2_hscale(unsigned char scale) {
    rt_a = scale;
    asm {
        lda g_rt_a
        sta 231  ; HGR_SCALE, $E7
    }
}

void a2_draw(int shape, unsigned char rot) {
    rt_x = shape & 255;
    rt_y = (shape >> 8) & 255;
    rt_a = rot;
    asm {
        ldx g_rt_x
        ldy g_rt_y
        lda g_rt_a
        jsr 62977  ; DRAW0, $F601
    }
}

void a2_xdraw(int shape, unsigned char rot) {
    rt_x = shape & 255;
    rt_y = (shape >> 8) & 255;
    rt_a = rot;
    asm {
        ldx g_rt_x
        ldy g_rt_y
        lda g_rt_a
        jsr 63069  ; XDRAW0, $F65D
    }
}
