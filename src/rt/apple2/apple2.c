#include "apple2.h"

// Staging cells for a ROM call's registers (see apple2.h's header comment).
unsigned char rt_a;
unsigned char rt_x;
unsigned char rt_y;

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
// Both are pure asm with no frame of their own, so nothing writes to page 2
// between GETLN returning and the line being copied out.
unsigned char a2_page2[256];
unsigned char a2_line[256];

void a2_page2_save() {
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
        ldai g_a2_page2+255
        sta 62
        ldai_hi g_a2_page2+255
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

// --- ProDOS MLI -----------------------------------------------------------------

// `p` as an untyped address.
int a2_addr(unsigned char *p) {
    unsigned int u;
    u = (unsigned int)p;
    return u;
}

// JSR $BF00 followed by the command byte and parameter-list address, which
// the MLI reads from the instruction stream and skips on return, then RTS.
// mli_patch() fills in bytes 3-5 before every call.
unsigned char mli_trampoline[7] = {32, 0, 191, 0, 0, 0, 96};

void mli_patch(unsigned char cmd, int paramsAddr) {
    mli_trampoline[3] = cmd;
    mli_trampoline[4] = paramsAddr & 255;
    mli_trampoline[5] = (paramsAddr >> 8) & 255;
}

int mli_call(unsigned char cmd, int paramsAddr) {
    mli_patch(cmd, paramsAddr);
    asm {
        jsr g_mli_trampoline
        sta g_rt_a
    }
    return rt_a;
}

int pd_path(unsigned char *dest, char *s) {
    int n;
    n = 0;
    while (s[n] != 0 && n < 64) {
        dest[n + 1] = s[n];
        n = n + 1;
    }
    dest[0] = n;
    return a2_addr(dest);
}

unsigned char pd_create_params[12];

int pd_create(int pathname, unsigned char access, unsigned char fileType, int auxType, unsigned char storageType) {
    pd_create_params[0] = 7;
    pd_create_params[1] = pathname & 255;
    pd_create_params[2] = (pathname >> 8) & 255;
    pd_create_params[3] = access;
    pd_create_params[4] = fileType;
    pd_create_params[5] = auxType & 255;
    pd_create_params[6] = (auxType >> 8) & 255;
    pd_create_params[7] = storageType;
    pd_create_params[8] = 0;
    pd_create_params[9] = 0;
    pd_create_params[10] = 0;
    pd_create_params[11] = 0;
    return mli_call(192, a2_addr(&pd_create_params[0]));  // CREATE, $C0
}

unsigned char pd_destroy_params[3];

int pd_destroy(int pathname) {
    pd_destroy_params[0] = 1;
    pd_destroy_params[1] = pathname & 255;
    pd_destroy_params[2] = (pathname >> 8) & 255;
    return mli_call(193, a2_addr(&pd_destroy_params[0]));  // DESTROY, $C1
}

unsigned char pd_rename_params[5];

int pd_rename(int pathname, int newPathname) {
    pd_rename_params[0] = 2;
    pd_rename_params[1] = pathname & 255;
    pd_rename_params[2] = (pathname >> 8) & 255;
    pd_rename_params[3] = newPathname & 255;
    pd_rename_params[4] = (newPathname >> 8) & 255;
    return mli_call(194, a2_addr(&pd_rename_params[0]));  // RENAME, $C2
}

unsigned char pd_set_info_params[14];

int pd_set_file_info(int pathname, unsigned char access, unsigned char fileType, int auxType, int modDate, int modTime) {
    pd_set_info_params[0] = 7;
    pd_set_info_params[1] = pathname & 255;
    pd_set_info_params[2] = (pathname >> 8) & 255;
    pd_set_info_params[3] = access;
    pd_set_info_params[4] = fileType;
    pd_set_info_params[5] = auxType & 255;
    pd_set_info_params[6] = (auxType >> 8) & 255;
    pd_set_info_params[7] = 0;
    pd_set_info_params[8] = 0;
    pd_set_info_params[9] = 0;
    pd_set_info_params[10] = modDate & 255;
    pd_set_info_params[11] = (modDate >> 8) & 255;
    pd_set_info_params[12] = modTime & 255;
    pd_set_info_params[13] = (modTime >> 8) & 255;
    return mli_call(195, a2_addr(&pd_set_info_params[0]));  // SET_FILE_INFO, $C3
}

unsigned char pd_info_params[18];

int pd_get_file_info(int pathname) {
    pd_info_params[0] = 10;
    pd_info_params[1] = pathname & 255;
    pd_info_params[2] = (pathname >> 8) & 255;
    return mli_call(196, a2_addr(&pd_info_params[0]));  // GET_FILE_INFO, $C4
}

int pd_info_word(int offset) {
    return pd_info_params[offset] + (pd_info_params[offset + 1] * 256);
}

unsigned char pd_info_access() {
    return pd_info_params[3];
}

unsigned char pd_info_file_type() {
    return pd_info_params[4];
}

int pd_info_aux_type() {
    return pd_info_word(5);
}

unsigned char pd_info_storage_type() {
    return pd_info_params[7];
}

int pd_info_blocks_used() {
    return pd_info_word(8);
}

int pd_info_mod_date() {
    return pd_info_word(10);
}

int pd_info_mod_time() {
    return pd_info_word(12);
}

int pd_info_create_date() {
    return pd_info_word(14);
}

int pd_info_create_time() {
    return pd_info_word(16);
}

unsigned char pd_on_line_params[4];

int pd_on_line(unsigned char unitNum, int dataBuffer) {
    pd_on_line_params[0] = 2;
    pd_on_line_params[1] = unitNum;
    pd_on_line_params[2] = dataBuffer & 255;
    pd_on_line_params[3] = (dataBuffer >> 8) & 255;
    return mli_call(197, a2_addr(&pd_on_line_params[0]));  // ON_LINE, $C5
}

unsigned char pd_prefix_params[3];

int pd_set_prefix(int pathname) {
    pd_prefix_params[0] = 1;
    pd_prefix_params[1] = pathname & 255;
    pd_prefix_params[2] = (pathname >> 8) & 255;
    return mli_call(198, a2_addr(&pd_prefix_params[0]));  // SET_PREFIX, $C6
}

int pd_get_prefix(int dataBuffer) {
    pd_prefix_params[0] = 1;
    pd_prefix_params[1] = dataBuffer & 255;
    pd_prefix_params[2] = (dataBuffer >> 8) & 255;
    return mli_call(199, a2_addr(&pd_prefix_params[0]));  // GET_PREFIX, $C7
}

unsigned char pd_open_params[6];

int pd_open(int pathname, int buffer) {
    pd_open_params[0] = 3;
    pd_open_params[1] = pathname & 255;
    pd_open_params[2] = (pathname >> 8) & 255;
    pd_open_params[3] = buffer & 255;
    pd_open_params[4] = (buffer >> 8) & 255;
    pd_open_params[5] = 0;
    return mli_call(200, a2_addr(&pd_open_params[0]));  // OPEN, $C8
}

unsigned char pd_open_refnum() {
    return pd_open_params[5];
}

unsigned char pd_newline_params[4];

int pd_newline(unsigned char refNum, unsigned char enableMask, unsigned char newlineChar) {
    pd_newline_params[0] = 3;
    pd_newline_params[1] = refNum;
    pd_newline_params[2] = enableMask;
    pd_newline_params[3] = newlineChar;
    return mli_call(201, a2_addr(&pd_newline_params[0]));  // NEWLINE, $C9
}

unsigned char pd_read_params[8];

int pd_read(unsigned char refNum, int dataBuffer, int requestCount) {
    pd_read_params[0] = 4;
    pd_read_params[1] = refNum;
    pd_read_params[2] = dataBuffer & 255;
    pd_read_params[3] = (dataBuffer >> 8) & 255;
    pd_read_params[4] = requestCount & 255;
    pd_read_params[5] = (requestCount >> 8) & 255;
    pd_read_params[6] = 0;
    pd_read_params[7] = 0;
    return mli_call(202, a2_addr(&pd_read_params[0]));  // READ, $CA
}

int pd_read_transcount() {
    return pd_read_params[6] + (pd_read_params[7] * 256);
}

unsigned char pd_write_params[8];

int pd_write(unsigned char refNum, int dataBuffer, int requestCount) {
    pd_write_params[0] = 4;
    pd_write_params[1] = refNum;
    pd_write_params[2] = dataBuffer & 255;
    pd_write_params[3] = (dataBuffer >> 8) & 255;
    pd_write_params[4] = requestCount & 255;
    pd_write_params[5] = (requestCount >> 8) & 255;
    pd_write_params[6] = 0;
    pd_write_params[7] = 0;
    return mli_call(203, a2_addr(&pd_write_params[0]));  // WRITE, $CB
}

int pd_write_transcount() {
    return pd_write_params[6] + (pd_write_params[7] * 256);
}

unsigned char pd_close_params[2];

int pd_close(unsigned char refNum) {
    pd_close_params[0] = 1;
    pd_close_params[1] = refNum;
    return mli_call(204, a2_addr(&pd_close_params[0]));  // CLOSE, $CC
}

unsigned char pd_flush_params[2];

int pd_flush(unsigned char refNum) {
    pd_flush_params[0] = 1;
    pd_flush_params[1] = refNum;
    return mli_call(205, a2_addr(&pd_flush_params[0]));  // FLUSH, $CD
}

unsigned char pd_mark_params[5];

int pd_set_mark(unsigned char refNum, long position) {
    pd_mark_params[0] = 2;
    pd_mark_params[1] = refNum;
    pd_mark_params[2] = position & 255;
    pd_mark_params[3] = (position >> 8) & 255;
    pd_mark_params[4] = (position >> 16) & 255;
    return mli_call(206, a2_addr(&pd_mark_params[0]));  // SET_MARK, $CE
}

int pd_get_mark(unsigned char refNum) {
    pd_mark_params[0] = 2;
    pd_mark_params[1] = refNum;
    pd_mark_params[2] = 0;
    pd_mark_params[3] = 0;
    pd_mark_params[4] = 0;
    return mli_call(207, a2_addr(&pd_mark_params[0]));  // GET_MARK, $CF
}

// The 3-byte little-endian value at params[2..4].
long pd_three_bytes(unsigned char *params) {
    long v;
    v = params[4];
    v = (v << 8) | params[3];
    v = (v << 8) | params[2];
    return v;
}

long pd_mark() {
    return pd_three_bytes(&pd_mark_params[0]);
}

unsigned char pd_eof_params[5];

int pd_set_eof(unsigned char refNum, long eof) {
    pd_eof_params[0] = 2;
    pd_eof_params[1] = refNum;
    pd_eof_params[2] = eof & 255;
    pd_eof_params[3] = (eof >> 8) & 255;
    pd_eof_params[4] = (eof >> 16) & 255;
    return mli_call(208, a2_addr(&pd_eof_params[0]));  // SET_EOF, $D0
}

int pd_get_eof(unsigned char refNum) {
    pd_eof_params[0] = 2;
    pd_eof_params[1] = refNum;
    pd_eof_params[2] = 0;
    pd_eof_params[3] = 0;
    pd_eof_params[4] = 0;
    return mli_call(209, a2_addr(&pd_eof_params[0]));  // GET_EOF, $D1
}

long pd_eof() {
    return pd_three_bytes(&pd_eof_params[0]);
}

unsigned char pd_buf_params[4];

int pd_set_buf(unsigned char refNum, int buffer) {
    pd_buf_params[0] = 2;
    pd_buf_params[1] = refNum;
    pd_buf_params[2] = buffer & 255;
    pd_buf_params[3] = (buffer >> 8) & 255;
    return mli_call(210, a2_addr(&pd_buf_params[0]));  // SET_BUF, $D2
}

int pd_get_buf(unsigned char refNum) {
    pd_buf_params[0] = 2;
    pd_buf_params[1] = refNum;
    pd_buf_params[2] = 0;
    pd_buf_params[3] = 0;
    return mli_call(211, a2_addr(&pd_buf_params[0]));  // GET_BUF, $D3
}

int pd_buf() {
    return pd_buf_params[2] + (pd_buf_params[3] * 256);
}

unsigned char pd_block_params[6];

int pd_block_call(unsigned char cmd, unsigned char unitNum, int dataBuffer, int blockNum) {
    pd_block_params[0] = 3;
    pd_block_params[1] = unitNum;
    pd_block_params[2] = dataBuffer & 255;
    pd_block_params[3] = (dataBuffer >> 8) & 255;
    pd_block_params[4] = blockNum & 255;
    pd_block_params[5] = (blockNum >> 8) & 255;
    return mli_call(cmd, a2_addr(&pd_block_params[0]));
}

int pd_read_block(unsigned char unitNum, int dataBuffer, int blockNum) {
    return pd_block_call(128, unitNum, dataBuffer, blockNum);  // READ_BLOCK, $80
}

int pd_write_block(unsigned char unitNum, int dataBuffer, int blockNum) {
    return pd_block_call(129, unitNum, dataBuffer, blockNum);  // WRITE_BLOCK, $81
}

unsigned char pd_time_params[1];

int pd_get_time() {
    pd_time_params[0] = 0;
    return mli_call(130, a2_addr(&pd_time_params[0]));  // GET_TIME, $82
}

unsigned char pd_int_params[4];

int pd_alloc_interrupt(int intCode) {
    pd_int_params[0] = 2;
    pd_int_params[1] = 0;
    pd_int_params[2] = intCode & 255;
    pd_int_params[3] = (intCode >> 8) & 255;
    return mli_call(64, a2_addr(&pd_int_params[0]));  // ALLOC_INTERRUPT, $40
}

unsigned char pd_int_num() {
    return pd_int_params[1];
}

int pd_dealloc_interrupt(unsigned char intNum) {
    pd_int_params[0] = 1;
    pd_int_params[1] = intNum;
    return mli_call(65, a2_addr(&pd_int_params[0]));  // DEALLOC_INTERRUPT, $41
}

unsigned char pd_quit_params[7] = {4, 0, 0, 0, 0, 0, 0};

int pd_quit() {
    return mli_call(101, a2_addr(&pd_quit_params[0]));  // QUIT, $65
}

int pd_date() {
    asm {
        lda 49040  ; DATE low, $BF90
        sta g_rt_a
        lda 49041  ; DATE high, $BF91
        sta g_rt_x
    }
    return rt_a + (rt_x * 256);
}

int pd_time() {
    asm {
        lda 49042  ; TIME low (minute), $BF92
        sta g_rt_a
        lda 49043  ; TIME high (hour), $BF93
        sta g_rt_x
    }
    return rt_a + (rt_x * 256);
}

unsigned char pd_level() {
    asm {
        lda 49044  ; LEVEL, $BF94
        sta g_rt_a
    }
    return rt_a;
}

void pd_set_level(unsigned char level) {
    rt_a = level;
    asm {
        lda g_rt_a
        sta 49044  ; LEVEL, $BF94
    }
}

unsigned char pd_machid() {
    asm {
        lda 49048  ; MACHID, $BF98
        sta g_rt_a
    }
    return rt_a;
}

unsigned char pd_devnum() {
    asm {
        lda 48944  ; DEVNUM, $BF30
        sta g_rt_a
    }
    return rt_a;
}

unsigned char pd_kversion() {
    asm {
        lda 49151  ; KVERSION, $BFFF
        sta g_rt_a
    }
    return rt_a;
}
