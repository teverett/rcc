#include "rp2350.h"

// Register addresses taken from the RP2350 datasheet's SIO, IO_BANK0, PADS_BANK0, RESETS and
// UART0 chapters. This library never configures the clock generator (XOSC/PLL/clk_sys/
// clk_peri) or the power manager - that sequencing is the one piece of RP2350 bring-up this
// project deliberately doesn't model (see docs/platforms.md's own rp2350 section) - so every
// peripheral here runs off whatever clock is already running when `_start` reaches `main`,
// which on a freshly reset chip is clk_peri sourced from the unconfigured ~12MHz ring
// oscillator.

#define RP2350_SIO_BASE 0xd0000000
#define RP2350_SIO_GPIO_IN 0x004
#define RP2350_SIO_GPIO_OUT_SET 0x018
#define RP2350_SIO_GPIO_OUT_CLR 0x020
#define RP2350_SIO_GPIO_OE_SET 0x038
#define RP2350_SIO_GPIO_OE_CLR 0x040

#define RP2350_IO_BANK0_BASE 0x40028000
// Pin n's status word sits at IO_BANK0_BASE + 8*n; its CTRL word (FUNCSEL in bits [4:0]) follows
// 4 bytes later.
#define RP2350_IO_BANK0_CTRL_OFFSET 4

#define RP2350_PADS_BANK0_BASE 0x40038000
// Offset 0 is PADS_BANK0's own VOLTAGE_SELECT register, shared by every pin; pin n's own pad
// control word starts 4 bytes in.
#define RP2350_PADS_BANK0_GPIO0_OFFSET 4
// IE (input enable, bit 6) set and OD (output disable, bit 7) clear: the minimal pad
// configuration that lets both SIO's GPIO_IN read the pin and its GPIO_OUT drive it.
#define RP2350_PADS_IE 0x40

#define RP2350_RESETS_BASE 0x40020000
#define RP2350_RESETS_RESET_OFFSET 0x00
#define RP2350_RESETS_RESET_DONE_OFFSET 0x08
#define RP2350_RESETS_IO_BANK0_BIT 6
#define RP2350_RESETS_PADS_BANK0_BIT 9
#define RP2350_RESETS_UART0_BIT 26

#define RP2350_UART0_BASE 0x40070000
#define RP2350_UART_DR_OFFSET 0x00
#define RP2350_UART_FR_OFFSET 0x18
#define RP2350_UART_IBRD_OFFSET 0x24
#define RP2350_UART_FBRD_OFFSET 0x28
#define RP2350_UART_LCR_H_OFFSET 0x2C
#define RP2350_UART_CR_OFFSET 0x30
#define RP2350_UART_FR_TXFF 0x20  // bit 5: transmit FIFO full
#define RP2350_UART_FR_RXFE 0x10  // bit 4: receive FIFO empty

static unsigned int *rp2350_reg(unsigned int base, unsigned int offset) {
    return (unsigned int *)(base + offset);
}

// UART0's DR register is logically byte-wide (its top bits are read-only receive-error flags
// this library doesn't use); addressing it through a byte pointer instead of `rp2350_reg()`'s
// word pointer keeps every read/write here a plain same-width char<->unsigned char conversion.
static unsigned char *rp2350_regb(unsigned int base, unsigned int offset) {
    return (unsigned char *)(base + offset);
}

// Clears `bit` in RESETS_BASE's own RESET word (0 means "not held in reset") and spins until
// RESET_DONE reports the matching bit set. A no-op, safe to call repeatedly, if the peripheral
// is already out of reset.
static void rp2350_unreset(int bit) {
    unsigned int *resetReg;
    unsigned int *doneReg;
    unsigned int mask;
    resetReg = rp2350_reg(RP2350_RESETS_BASE, RP2350_RESETS_RESET_OFFSET);
    doneReg = rp2350_reg(RP2350_RESETS_BASE, RP2350_RESETS_RESET_DONE_OFFSET);
    mask = 1 << bit;
    *resetReg = (*resetReg) & (~mask);
    while (((*doneReg) & mask) == 0) {
    }
}

static void rp2350_set_funcsel(int pin, int funcsel) {
    unsigned int *ctrl;
    rp2350_unreset(RP2350_RESETS_IO_BANK0_BIT);
    rp2350_unreset(RP2350_RESETS_PADS_BANK0_BIT);
    ctrl = rp2350_reg(RP2350_IO_BANK0_BASE + 8 * pin, RP2350_IO_BANK0_CTRL_OFFSET);
    *ctrl = funcsel;
    *(rp2350_reg(RP2350_PADS_BANK0_BASE, RP2350_PADS_BANK0_GPIO0_OFFSET + 4 * pin)) = RP2350_PADS_IE;
}

void rp2350_gpio_init(int pin) {
    rp2350_set_funcsel(pin, RP2350_GPIO_FUNC_SIO);
}

void rp2350_gpio_set_dir(int pin, int isOutput) {
    unsigned int mask;
    mask = 1 << pin;
    if (isOutput) {
        *(rp2350_reg(RP2350_SIO_BASE, RP2350_SIO_GPIO_OE_SET)) = mask;
    } else {
        *(rp2350_reg(RP2350_SIO_BASE, RP2350_SIO_GPIO_OE_CLR)) = mask;
    }
}

void rp2350_gpio_put(int pin, int value) {
    unsigned int mask;
    mask = 1 << pin;
    if (value) {
        *(rp2350_reg(RP2350_SIO_BASE, RP2350_SIO_GPIO_OUT_SET)) = mask;
    } else {
        *(rp2350_reg(RP2350_SIO_BASE, RP2350_SIO_GPIO_OUT_CLR)) = mask;
    }
}

int rp2350_gpio_get(int pin) {
    unsigned int in;
    in = *(rp2350_reg(RP2350_SIO_BASE, RP2350_SIO_GPIO_IN));
    return (in >> pin) & 1u;
}

// PL011 baud-rate divisor, computed without floating point: BAUDDIV = clk / (16*baud),
// split into its integer part (IBRD) and a 6-bit fraction (FBRD = round(frac * 64)).
void rp2350_uart_init(int txPin, int rxPin, unsigned int baud, unsigned int clkHz) {
    unsigned int divTimes64;
    unsigned int ibrd;
    unsigned int fbrd;

    rp2350_set_funcsel(txPin, RP2350_GPIO_FUNC_UART);
    rp2350_set_funcsel(rxPin, RP2350_GPIO_FUNC_UART);
    rp2350_unreset(RP2350_RESETS_UART0_BIT);

    // Disable before reprogramming the baud rate, per the PL011 reference manual.
    *(rp2350_reg(RP2350_UART0_BASE, RP2350_UART_CR_OFFSET)) = 0;

    // clkHz*4 stays under 2^32 for any clk_peri frequency this chip can actually reach, so
    // plain 32-bit unsigned arithmetic is exact - no need for a wider intermediate.
    divTimes64 = (clkHz * 4) / baud;
    ibrd = divTimes64 >> 6;
    fbrd = divTimes64 & 0x3F;
    if (ibrd == 0) {
        ibrd = 1;
        fbrd = 0;
    }
    *(rp2350_reg(RP2350_UART0_BASE, RP2350_UART_IBRD_OFFSET)) = ibrd;
    *(rp2350_reg(RP2350_UART0_BASE, RP2350_UART_FBRD_OFFSET)) = fbrd;

    // 8 data bits (WLEN=3, bits [6:5]), FIFOs enabled (FEN, bit 4).
    *(rp2350_reg(RP2350_UART0_BASE, RP2350_UART_LCR_H_OFFSET)) = (3 << 5) | (1 << 4);
    // UARTEN (bit 0), TXE (bit 8), RXE (bit 9).
    *(rp2350_reg(RP2350_UART0_BASE, RP2350_UART_CR_OFFSET)) = 1 | (1 << 8) | (1 << 9);
}

void rp2350_uart_putc(char c) {
    unsigned int *fr;
    fr = rp2350_reg(RP2350_UART0_BASE, RP2350_UART_FR_OFFSET);
    while ((*fr) & RP2350_UART_FR_TXFF) {
    }
    *(rp2350_regb(RP2350_UART0_BASE, RP2350_UART_DR_OFFSET)) = c;
}

void rp2350_uart_puts(char *s) {
    int i;
    i = 0;
    while (s[i] != 0) {
        rp2350_uart_putc(s[i]);
        i = i + 1;
    }
}

int rp2350_uart_rx_ready() {
    unsigned int *fr;
    fr = rp2350_reg(RP2350_UART0_BASE, RP2350_UART_FR_OFFSET);
    return ((*fr) & RP2350_UART_FR_RXFE) == 0;
}

char rp2350_uart_getc() {
    while (!rp2350_uart_rx_ready()) {
    }
    return *(rp2350_regb(RP2350_UART0_BASE, RP2350_UART_DR_OFFSET));
}
