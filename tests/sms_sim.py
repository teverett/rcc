"""A Sega Master System model for running rcc --target=z80-sms cartridge images on z80-python.

SmsSim(path) loads a linked `--format=raw` (or padded `sms`) cartridge image at $0000 and starts
it at $0000, as the Z80 does at reset. run() steps the CPU until it reaches a `JP` to itself (the
entry sequence's halt loop) and returns HL, main's return value, as an unsigned 16-bit number.
`pause_at` lists step counts at which the Pause button raises an NMI.

Memory (SMS Power!, "Memory map"): $0000-$BFFF is cartridge ROM, $C000-$DFFF is 8KB of RAM,
mirrored at $E000-$FFFF. A write to ROM is ignored, as on the real machine, and counted in
`rom_writes`.

I/O ports, decoded on the low address byte (SMS Power!, "Port map"):
  - $00-$3F written: even ports the memory control register (`mem_control`), odd ports the I/O
    control register (`io_control`, SMS Power!, "Peripheral ports": bits 0-3 TR/TH directions,
    1 = input, bits 4-7 their output levels).
  - $40-$7F written: SN76489, modeled as its eight registers (three 10-bit tone periods, the noise
    control, four 4-bit attenuations) plus a log of every byte in `sound_log`.
  - $40-$7F read: `vcount` at even ports, `hcount` at odd ones.
  - $80-$BF: the VDP, data at even ports and control/status at odd ones (Charles MacDonald, "Sega
    Master System VDP documentation"). Modeled: the two-byte control latch with its code bits
    (0 VRAM read, which pre-loads the read buffer, 1 VRAM write, 2 register write, 3 CRAM write),
    auto-incrementing 16KB VRAM, the read buffer a data-port read returns, the 32-byte CRAM
    (SMS Power!, "Palette": one %00BBGGRR byte per entry, written directly, addresses mirrored
    every 32), registers 0-15, and the status register (reading it clears its top three bits and
    the control latch). `vblank_every` sets the frame flag after that many status reads.
  - $C0-$FF read: even ports `ctrl_a` ($DC), odd ports `ctrl_b` ($DD, active low). Bits 6 and 7 of
    $DD are the port A and port B TH lines: a TH line set to output in `io_control` reads back its
    output level, except on a Japanese console (`japanese`), where both always read 0.
"""

import sys

from z80_python import Z80CPU


class SmsSim:
    def __init__(self, path, vblank_every=0, pause_at=()):
        data = open(path, "rb").read()
        self.rom = bytearray(0xC000)
        self.rom[:min(len(data), 0xC000)] = data[:0xC000]
        self.ram = bytearray(0x2000)
        self.rom_writes = 0
        self.vram = bytearray(0x4000)
        self.cram = bytearray(32)
        self.regs = [0] * 16
        self.vdp_addr = 0
        self.vdp_code = 0
        self.vdp_latch = None
        self.read_buffer = 0
        self.status = 0
        self.status_reads = 0
        self.vblank_every = vblank_every
        self.pause_at = sorted(pause_at)
        self.mem_control = 0
        self.io_control = 0xFF
        self.japanese = False
        self.ctrl_a = 0xFF
        self.ctrl_b = 0xFF
        self.vcount = 0
        self.hcount = 0
        self.tone = [0, 0, 0]
        self.noise = 0
        self.attenuation = [0x0F, 0x0F, 0x0F, 0x0F]
        self.sound_latch = (0, 0)
        self.sound_log = []
        self.port_writes = []
        self.cpu = Z80CPU(self.read, self.write, read_port=self.in_port, write_port=self.out_port)
        self.cpu.pc = 0

    # --- memory ----------------------------------------------------------------

    def read(self, addr):
        addr &= 0xFFFF
        if addr >= 0xC000:
            return self.ram[addr & 0x1FFF]
        return self.rom[addr]

    def write(self, addr, value):
        addr &= 0xFFFF
        if addr >= 0xC000:
            self.ram[addr & 0x1FFF] = value & 0xFF
        else:
            self.rom_writes += 1

    def ram_word(self, addr):
        return self.read(addr) | (self.read(addr + 1) << 8)

    # --- I/O ports ---------------------------------------------------------------

    def th_inputs(self):
        if self.japanese:
            return 0
        bits = 0
        for direction, level, line in ((0x02, 0x20, 0x40), (0x08, 0x80, 0x80)):
            if self.io_control & direction or self.io_control & level:
                bits |= line
        return bits

    def in_port(self, port):
        port &= 0xFF
        if 0x40 <= port <= 0x7F:
            return self.hcount if port & 1 else self.vcount
        if 0x80 <= port <= 0xBF:
            self.vdp_latch = None
            if port & 1:
                self.status_reads += 1
                if self.vblank_every and self.status_reads % self.vblank_every == 0:
                    self.status |= 0x80
                value = self.status
                self.status &= 0x1F
                return value
            value = self.read_buffer
            self.read_buffer = self.vram[self.vdp_addr]
            self.vdp_addr = (self.vdp_addr + 1) & 0x3FFF
            return value
        if port >= 0xC0:
            if port & 1:
                return (self.ctrl_b & 0x3F) | self.th_inputs()
            return self.ctrl_a
        return 0xFF

    def out_port(self, port, value):
        port &= 0xFF
        value &= 0xFF
        self.port_writes.append((port, value))
        if port <= 0x3F:
            if port & 1:
                self.io_control = value
            else:
                self.mem_control = value
        elif port <= 0x7F:
            self.psg_write(value)
        elif port <= 0xBF:
            if port & 1:
                self.control_write(value)
            else:
                self.data_write(value)

    def control_write(self, value):
        if self.vdp_latch is None:
            self.vdp_latch = value
            return
        lo, hi = self.vdp_latch, value
        self.vdp_latch = None
        self.vdp_code = hi >> 6
        self.vdp_addr = lo | ((hi & 0x3F) << 8)
        if self.vdp_code == 0:
            self.read_buffer = self.vram[self.vdp_addr]
            self.vdp_addr = (self.vdp_addr + 1) & 0x3FFF
        elif self.vdp_code == 2:
            self.regs[hi & 0x0F] = lo

    def data_write(self, value):
        self.vdp_latch = None
        if self.vdp_code == 3:
            self.cram[self.vdp_addr & 0x1F] = value & 0x3F
        else:
            self.vram[self.vdp_addr] = value
        self.read_buffer = value
        self.vdp_addr = (self.vdp_addr + 1) & 0x3FFF

    def psg_write(self, value):
        self.sound_log.append(value)
        if value & 0x80:
            channel, is_volume = (value >> 5) & 3, (value >> 4) & 1
            self.sound_latch = (channel, is_volume)
            if is_volume:
                self.attenuation[channel] = value & 0x0F
            elif channel < 3:
                self.tone[channel] = (self.tone[channel] & 0x3F0) | (value & 0x0F)
            else:
                self.noise = value & 0x07
        else:
            channel, is_volume = self.sound_latch
            if not is_volume and channel < 3:
                self.tone[channel] = (self.tone[channel] & 0x0F) | ((value & 0x3F) << 4)

    # --- running -----------------------------------------------------------------

    def run(self, max_steps=20_000_000):
        cpu = self.cpu
        pauses = list(self.pause_at)
        for step in range(max_steps):
            if pauses and step == pauses[0]:
                pauses.pop(0)
                cpu.request_non_maskable_interrupt()
            pc = cpu.pc
            cpu.step()
            if cpu.pc == pc and self.read(pc) == 0xC3 and (self.read(pc + 1) | self.read(pc + 2) << 8) == pc:
                return (cpu.h << 8) | cpu.l
        raise RuntimeError("never reached the halt loop")

    # --- inspection helpers ---------------------------------------------------------

    def name_entry(self, col, row):
        base = (self.regs[2] & 0x0E) << 10
        addr = base + (row * 32 + col) * 2
        return self.vram[addr] | (self.vram[addr + 1] << 8)

    def sprite(self, n):
        base = (self.regs[5] & 0x7E) << 7
        return (self.vram[base + n], self.vram[base + 0x80 + 2 * n], self.vram[base + 0x81 + 2 * n])


if __name__ == "__main__":
    sim = SmsSim(sys.argv[1])
    print(sim.run())
