#ifndef RCC_RT_VECTREX_H
#define RCC_RT_VECTREX_H

// GCE Vectrex runtime for rcc's 6809 backend (--target=6809-vectrex).
//
// The Vectrex has no video RAM: the display is an analog vector CRT the BIOS drives through the
// VIA, DAC and multiplexer in real time. Every function here wraps one subroutine of the
// console's own BIOS ROM ($F000-$FFFF), or reads or writes one of the BIOS's documented RAM
// variables ($C800-$C87F). Entry addresses, register conventions, RAM locations and data formats
// come from the commented disassembly of the GCE BIOS by Bruce Tomlin and Fred Taft, as revised by
// Christopher Salomon (bios.asm and its VECTREX.INC equates, published at
// playvectrex.com/designit/chrissalo/), which reassembles the production "rev_a" BIOS. No later BIOS
// revision moves any entry point used here.
//
// Every wrapper sets DP to $D0 (the VIA page) before calling the BIOS, as each routine's entry
// conditions require, and leaves it there; rcc's generated code never uses direct-page addressing,
// so DP is otherwise unused. Wrappers save U and Y around routines that change them.
//
// Coordinates follow the BIOS: signed 8-bit offsets, positive x to the right and positive y up,
// measured from the current beam position and multiplied by the current scale factor. The beam
// returns to the screen centre after vectrex_wait_recal(), vectrex_reset0ref() and
// vectrex_print_str().
//
// Not wrapped: the score routines (Add_Score_*, Compare_Score, New_High_Score), the rotation and
// rise/run routines (Rot_VL*, Rise_Run_*), Select_Game, Explosion_Snd and the patterned vector-list
// routines (Draw_VLp*, Draw_Pat_VL*, Draw_VL_mode). Their parameter blocks are documented in the
// same listing but are not exposed here.

// Waits for the refresh timer (VIA timer 2) to expire, restarts it, and recalibrates the
// integrators with the beam at the centre (Wait_Recal, $F192). Call once per frame before drawing.
void vectrex_wait_recal();

// Number of times vectrex_wait_recal() has run, from the BIOS loop counter Vec_Loop_Count ($C825).
unsigned vectrex_frame_count();

// Zeroes the integrators and returns the beam to the centre (Reset0Ref, $F354).
void vectrex_reset0ref();

// Sets the beam brightness used for lines and text (Intensity_a, $F2AB): 0 is off, $7F is normal,
// $FF is brightest. The value is kept in Vec_Brightness ($C827).
void vectrex_intensity(unsigned char level);

// Sets the scale factor (VIA timer 1 low latch, $D004) that every move and line length is
// multiplied by. The BIOS initialises it to $7F; vectrex_print_str() also leaves it at $7F.
void vectrex_set_scale(unsigned char scale);

// Sets how long vectrex_dot() leaves the beam on a dot, Vec_Dot_Dwell ($C828). The BIOS
// initialises it to 5.
void vectrex_set_dot_dwell(unsigned char dwell);

// Moves the beam by (x, y) without drawing (Moveto_d, $F312: A = y, B = x).
void vectrex_moveto(signed char x, signed char y);

// Moves the beam by (x, y) and draws a dot there (Dot_d, $F2C3: A = y, B = x).
void vectrex_dot(signed char x, signed char y);

// Draws one line from the beam position by (x, y), leaving the beam at the end of the line
// (Draw_Line_d, $F3DF: A = y, B = x, with Vec_Misc_Count $C823 = 0 so exactly one line is drawn).
void vectrex_draw_line(signed char x, signed char y);

// Draws a vector list from the beam position (Draw_VLc, $F3CE: X = list). The list is
// `n, y1, x1, y2, x2, ...`: n is the number of lines minus one, followed by n + 1 (y, x) offsets,
// each drawn from the end of the previous line.
void vectrex_draw_vlc(const signed char *list);

// Same list format as vectrex_draw_vlc(), but the first (y, x) pair is a move rather than a line,
// so n lines are drawn after it (Mov_Draw_VLc_a, $F3AD: X = list).
void vectrex_moveto_draw_vlc(const signed char *list);

// Longest string vectrex_print_str() prints; longer strings are cut short.
#define VECTREX_TEXT_MAX 32

// Sets the text cell size, Vec_Text_Height ($C82A) and Vec_Text_Width ($C82B). Height is
// negative for upright text; the BIOS start-up screen uses -8 and $48 (the values the BIOS sets
// before running a cartridge).
void vectrex_text_size(signed char height, unsigned char width);

// Prints a NUL-terminated string with its top-left corner at (x, y) from the screen centre, in
// the BIOS vector font (Print_Str_d, $F37A: A = y, B = x, U = the string ending in $80). The font
// defines character codes $20-$6F: $20-$5F are the ASCII space, punctuation, digits and upper-case
// letters, and $60-$6F (lower-case a-o) are icons. The string is copied to a buffer on the stack
// to add the $80 terminator, at most VECTREX_TEXT_MAX characters. Print_Str_d sets the scale
// factor to $7F and returns the beam to the centre.
void vectrex_print_str(signed char x, signed char y, const char *s);

// Joystick button bits, as returned by vectrex_read_buttons() and vectrex_buttons_held().
#define VECTREX_JOY1_BUTTON1 0x01
#define VECTREX_JOY1_BUTTON2 0x02
#define VECTREX_JOY1_BUTTON3 0x04
#define VECTREX_JOY1_BUTTON4 0x08
#define VECTREX_JOY2_BUTTON1 0x10
#define VECTREX_JOY2_BUTTON2 0x20
#define VECTREX_JOY2_BUTTON3 0x40
#define VECTREX_JOY2_BUTTON4 0x80

// Reads all eight buttons (Read_Btns, $F1BA) and returns the ones that went from released to
// pressed since the previous call (also stored in Vec_Buttons, $C811).
unsigned char vectrex_read_buttons();

// The buttons that were down at the last vectrex_read_buttons() call, Vec_Btn_State ($C80F).
unsigned char vectrex_buttons_held();

// Reads both joysticks' positions (Joy_Digital, $F1F8) as -64, 0 or 64 per axis: negative is
// left or down, positive is right or up. Uses the BIOS's default axis selection (Vec_Joy_Mux,
// $C81F-$C822 = 1, 3, 5, 7: stick 1 x, stick 1 y, stick 2 x, stick 2 y).
void vectrex_read_joysticks();

// Reads both joysticks' positions as signed values from -128 to 127 by successive approximation
// (Joy_Analog, $F1F5), at the resolution in Vec_Joy_Resltn ($C81A, 0 = finest, the BIOS default).
void vectrex_read_joysticks_analog();

// The axis values the last joystick read stored, Vec_Joy_1_X..Vec_Joy_2_Y ($C81B-$C81E).
signed char vectrex_joy1_x();
signed char vectrex_joy1_y();
signed char vectrex_joy2_x();
signed char vectrex_joy2_y();

// Writes `value` to AY-3-8912 register `reg` (0-14) and to the BIOS's shadow copy at
// Vec_Snd_Shadow ($C800 + reg) (Sound_Byte, $F256: A = reg, B = value).
void vectrex_sound_byte(unsigned char reg, unsigned char value);

// Writes 0 to every sound-chip register and its shadow copy and clears the music work buffer
// (Clear_Sound, $F272), then clears Vec_Music_Flag ($C856) so no music is playing.
void vectrex_sound_off();

// Music in the BIOS's own format: a pointer to a 16-byte ADSR table, a pointer to an 8-byte
// "twang" table, then note bytes (see Init_Music in the BIOS listing). These are the tunes in the
// BIOS ROM itself.
#define VECTREX_MUSIC_POWER_ON ((unsigned char *)0xFD0Du)
#define VECTREX_MUSIC_BERZERK ((unsigned char *)0xFD1Du)
#define VECTREX_MUSIC_FD81 ((unsigned char *)0xFD81u)
#define VECTREX_MUSIC_SCRAMBLE ((unsigned char *)0xFDD3u)
#define VECTREX_MUSIC_SOLAR_QUEST ((unsigned char *)0xFE38u)
#define VECTREX_MUSIC_FE76 ((unsigned char *)0xFE76u)
#define VECTREX_MUSIC_FEC6 ((unsigned char *)0xFEC6u)
#define VECTREX_MUSIC_MELODY_MASTER ((unsigned char *)0xFEF8u)
#define VECTREX_MUSIC_FF26 ((unsigned char *)0xFF26u)
#define VECTREX_MUSIC_FF44 ((unsigned char *)0xFF44u)
#define VECTREX_MUSIC_FF62 ((unsigned char *)0xFF62u)
#define VECTREX_MUSIC_FF7A ((unsigned char *)0xFF7Au)
#define VECTREX_MUSIC_FF8F ((unsigned char *)0xFF8Fu)

// Requests that music start on the next vectrex_music_update() (Vec_Music_Flag $C856 = 1).
void vectrex_music_start();

// Advances the music by one frame (Init_Music_chk, $F687, called with DP = $C8 and U = tune). If
// vectrex_music_start() was just called it starts `tune`; while music is playing it ignores `tune`
// and continues; otherwise it does nothing. Call once per frame before vectrex_wait_recal(), then
// call vectrex_do_sound() after it, the order the BIOS's own start-up screen uses.
void vectrex_music_update(const unsigned char *tune);

// Writes the sound-chip registers the music work buffer changed since the last call (Do_Sound,
// $F289).
void vectrex_do_sound();

// Nonzero while music is starting or playing (Vec_Music_Flag, $C856).
unsigned char vectrex_music_playing();

// Advances the BIOS's 3-byte random seed and returns a pseudo-random byte (Random, $F517).
unsigned char vectrex_random();

#endif
