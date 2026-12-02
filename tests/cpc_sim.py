"""An Amstrad CPC model for running rcc --target=z80 images on z80-python.

CpcSim(path) loads a linked `--format=raw` image at $8000 and starts it there, in the state the
firmware leaves a RAM program in (SOFT968 section 2.4): both ROMs paged out, mode 1, interrupt
mode 1 with interrupts enabled. run() steps the CPU until it reaches a `JP` to itself (the entry
sequence's halt loop) and returns HL, main's return value.

Memory: 64KB of RAM. While the Gate Array's mode/ROM register has bit 2 clear, reads of
$0000-$3FFF come from the lower ROM; while bit 3 is clear, reads of $C000-$FFFF come from the
upper ROM. Both ROMs are filled with $A5 except for the lower ROM's $0038 interrupt entry. Writes
always reach RAM, as on the real machine.

I/O ports are decoded on the upper address byte only, as by the real machine (the same tests
caprice32's z80_IN_handler/z80_OUT_handler make):
  - Gate Array when A15-A14 = 01: function 0 selects a pen (bit 4 = border), 1 sets the
    selected pen's color (bits 0-4), 2 sets the mode/ROM register (bits 0-4), 3 is RAM banking
    (recorded only).
  - 8255 PPI when A11 = 0, with A9-A8 picking port A/B/C/control. Port C's low nibble is the
    keyboard line, bits 7-6 drive the PSG's BDIR/BC1: 11 latches port A as the register
    number, 10 writes port A into that register, 01 makes a port A read return the register
    (the keyboard matrix line for register 14, while register 7 bit 6 keeps the PSG's I/O port
    an input). Writing the control register with bit 7 set sets the port directions and clears
    the output latches, as on an 8255.
  - Anything else (the CRTC when A14 = 0, expansion peripherals when A10 = 0) is counted in
    `stray_io`.

`firmware_interrupts=True` raises a maskable interrupt every `interrupt_every` steps, serviced by
a stand-in for the firmware's handler at $0038 that does what the real one (6128 ROM $03E7,
copied to $B941) does to the Gate Array: `OUT (C),C` with BC', re-asserting the firmware's
mode/ROM byte. BC' starts as $7F8D (mode 1, both ROMs off).
"""

import sys

from z80_python import Z80CPU

BASE = 0x8000
FIRMWARE_ISR = bytes([0xD9, 0xED, 0x49, 0xD9, 0xFB, 0xC9])  # exx; out (c),c; exx; ei; ret


class CpcSim:
    def __init__(self, path, firmware_interrupts=False, interrupt_every=500):
        data = open(path, "rb").read()
        self.ram = bytearray(0x10000)
        self.ram[BASE:BASE + len(data)] = data
        self.image_end = BASE + len(data)
        self.ram[0x38:0x38 + len(FIRMWARE_ISR)] = FIRMWARE_ISR
        self.lower_rom = bytearray([0xA5]) * 0x4000
        self.lower_rom[0x38:0x38 + len(FIRMWARE_ISR)] = FIRMWARE_ISR
        self.upper_rom = bytearray([0xA5]) * 0x4000
        self.rom_config = 0x0D
        self.selected_pen = 0
        self.pens = [None] * 17
        self.ga_ports = []
        self.ram_config_writes = []
        self.stray_io = []
        self.ppi_control = 0x82
        self.port_a = 0
        self.port_c = 0
        self.psg_select = 0
        self.psg = [0] * 16
        self.psg_writes = []
        self.keyboard = [0xFF] * 16
        self.keyboard_reads = 0
        self.firmware_interrupts = firmware_interrupts
        self.interrupt_every = interrupt_every
        self.interrupts_taken = 0
        self.cpu = Z80CPU(self.read, self.write, read_port=self.in_port, write_port=self.out_port)
        self.cpu.pc = BASE
        self.cpu.sp = 0xBFFA
        self.cpu.im = 1
        self.cpu.iff1 = 1
        self.cpu.iff2 = 1
        self.cpu.bc_ = 0x7F8D

    @property
    def mode(self):
        return self.rom_config & 3

    def press(self, key):
        self.keyboard[key >> 3] &= ~(1 << (key & 7)) & 0xFF

    # --- memory ----------------------------------------------------------------

    def read(self, addr):
        addr &= 0xFFFF
        if addr < 0x4000 and not self.rom_config & 0x04:
            return self.lower_rom[addr]
        if addr >= 0xC000 and not self.rom_config & 0x08:
            return self.upper_rom[addr - 0xC000]
        return self.ram[addr]

    def write(self, addr, value):
        self.ram[addr & 0xFFFF] = value & 0xFF

    # --- I/O ports ---------------------------------------------------------------

    def psg_strobe(self):
        control = self.port_c & 0xC0
        if control == 0xC0:
            if self.port_a < 16:
                self.psg_select = self.port_a
        elif control == 0x80:
            self.psg[self.psg_select] = self.port_a
            self.psg_writes.append((self.psg_select, self.port_a))

    def in_port(self, port):
        hi = (port >> 8) & 0xFF
        if not hi & 0x08:
            which = hi & 3
            if which == 0 and self.ppi_control & 0x10:
                if (self.port_c & 0xC0) == 0x40 and self.psg_select == 14:
                    self.keyboard_reads += 1
                    row = self.keyboard[self.port_c & 0x0F]
                    return row if not self.psg[7] & 0x40 else row & self.psg[14]
                return 0xFF
            if which == 0:
                return self.port_a
            if which == 2:
                return self.port_c
            return 0x5E
        self.stray_io.append(("in", port))
        return 0xFF

    def out_port(self, port, value):
        hi = (port >> 8) & 0xFF
        value &= 0xFF
        handled = False
        if (hi & 0xC0) == 0x40:
            handled = True
            self.ga_ports.append(port)
            function = value >> 6
            if function == 0:
                self.selected_pen = 16 if value & 0x10 else value & 0x0F
            elif function == 1:
                self.pens[self.selected_pen] = value & 0x1F
            elif function == 2:
                self.rom_config = value & 0x1F
            else:
                self.ram_config_writes.append(value)
        if not hi & 0x08:
            handled = True
            which = hi & 3
            if which == 0:
                self.port_a = value
                if not self.ppi_control & 0x10:
                    self.psg_strobe()
            elif which == 2:
                self.port_c = value
                self.psg_strobe()
            elif which == 3:
                if value & 0x80:
                    self.ppi_control = value
                    self.port_a = 0
                    self.port_c = 0
                else:
                    bit = 1 << ((value >> 1) & 7)
                    self.port_c = self.port_c | bit if value & 1 else self.port_c & ~bit
                    self.psg_strobe()
        if not handled or not hi & 0x40 or not hi & 0x04:
            self.stray_io.append(("out", port, value))

    # --- running -----------------------------------------------------------------

    def run(self, max_steps=20_000_000):
        cpu = self.cpu
        for step in range(max_steps):
            if self.firmware_interrupts and step % self.interrupt_every == 0:
                cpu.request_maskable_interrupt()
            pc = cpu.pc
            cpu.step()
            if cpu.pc == 0x38:
                self.interrupts_taken += 1
            if cpu.pc == pc and self.read(pc) == 0xC3 and (self.read(pc + 1) | self.read(pc + 2) << 8) == pc:
                return (cpu.h << 8) | cpu.l
        raise RuntimeError("never reached the halt loop")

    # --- inspection helpers ---------------------------------------------------------

    @staticmethod
    def line_addr(y):
        return 0xC000 + (y >> 3) * 80 + ((y & 7) << 11)

    def pixel(self, x, y, mode):
        """The pen at (x, y), decoded the way MAME's amstrad_m.cpp mode lookup tables do."""
        if mode == 2:
            b = self.ram[self.line_addr(y) + (x >> 3)] << (x & 7)
            return (b & 0x80) >> 7
        if mode == 1:
            b = (self.ram[self.line_addr(y) + (x >> 2)] << (x & 3)) & 0xFF
            return ((b & 0x80) >> 7) | ((b & 0x08) >> 2)
        b = (self.ram[self.line_addr(y) + (x >> 1)] << (x & 1)) & 0xFF
        return ((b & 0x80) >> 7) | ((b & 0x20) >> 3) | ((b & 0x08) >> 2) | ((b & 0x02) << 2)


if __name__ == "__main__":
    sim = CpcSim(sys.argv[1])
    print(sim.run())
