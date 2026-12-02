#ifndef RCC_RT_VEX_H
#define RCC_RT_VEX_H

// Runtime for rcc's vex backend (--target=vex), covering the vex machine (docs/SPEC.md of the
// sibling vex project, /Users/tom/projects/vex): every reference device section 5 defines - a
// minimal console (ports 0x10/0x11 in, 0x18/0x19 out) and the halt port (0x00) - generic access
// to any other port, and section 3's interrupt machinery (SEI/CLI/HLT and the NMI/IRQ vectors).

// Writes one byte to standard output (port 0x18).
void vex_putc(unsigned char c);
// Writes one byte to standard error (port 0x19).
void vex_eputc(unsigned char c);
// Writes a NUL-terminated string to standard output, one character at a time via vex_putc().
void vex_puts(char *s);
// Writes a NUL-terminated string to standard error, one character at a time via vex_eputc().
void vex_eputs(char *s);

// Reads the next byte of standard input (port 0x10); 0 at end of input.
unsigned char vex_getc();
// 1 once standard input is exhausted, else 0 (port 0x11).
unsigned char vex_eof();

// Halts the machine with `code` as the process exit status (port 0x00) - never returns.
void vex_exit(int code);

// Reads one byte from any device port (DEI). Ports the reference interpreter doesn't define
// read as 0.
unsigned char vex_in(unsigned char port);
// Writes one byte to any device port (DEO). Writing port 0x00 halts the machine.
void vex_out(unsigned char port, unsigned char value);

// Enables the maskable interrupt (SEI). Takes effect after the instruction that follows it.
void vex_sei();
// Disables the maskable interrupt (CLI), immediately.
void vex_cli();
// Parks the machine until an NMI or IRQ is pending, masked or not (HLT), then returns - or, with
// interrupts enabled, runs that interrupt's handler first. Never returns if nothing can raise an
// interrupt (the reference interpreter raises an IRQ every 100ms only when run with -i).
void vex_hlt();

// Installs `handler` as the maskable-interrupt (IRQ) handler: writes a trampoline at
// VEX_IRQ_TRAMPOLINE that saves R0-R7, calls `handler` (a C function's address, `&fn`),
// restores R0-R7, re-enables interrupts and returns with IRET, then points the IRQ vector
// (0x0004) at it. Does not enable interrupts itself - call vex_sei() for that.
void vex_set_irq_handler(int handler);
// Same as vex_set_irq_handler() for the non-maskable interrupt: trampoline at
// VEX_NMI_TRAMPOLINE, vector at 0x0000. Interrupt entry clears `ie` for an NMI too, and the
// trampoline sets it again before IRET.
void vex_set_nmi_handler(int handler);

#define VEX_NMI_VECTOR      0x0000
#define VEX_IRQ_VECTOR      0x0004
#define VEX_IRQ_TRAMPOLINE  0x0010
#define VEX_NMI_TRAMPOLINE  0x0040

#endif
