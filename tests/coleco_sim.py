"""A ColecoVision model for running rcc --target=z80-coleco cartridge images on z80-python.

ColecoSim(path) loads a linked `--format=raw` (or padded `colecorom`) cartridge image at $8000
and starts it the way the BIOS does for a cartridge whose test bytes are $55,$AA or $AA,$55: by
jumping through the START_GAME pointer at $800A with SP at the BIOS's own $73B9. run() steps the
CPU until it reaches a `JP` to itself (the entry sequence's halt loop) and returns HL, main's
return value, as an unsigned 16-bit number.

Memory: $0000-$1FFF is the BIOS ROM (all zero here - no BIOS image is bundled), $6000-$7FFF is 1KB
of RAM mirrored eight times, $8000-$FFFF is the cartridge ROM. A write anywhere but RAM is ignored,
as on the real machine, and counted in `rom_writes`.

I/O ports, decoded on the low address byte only (A8-A15 are ignored, as by the real decoder):
  - $A0-$BF: TMS9928A VDP, data at even ports and control/status at odd ones. Modeled: the
    two-byte control latch (address set for read or write, register write), auto-incrementing
    16KB VRAM, the read-ahead buffer a data-port read returns, and the status register (reading
    it clears its top three bits and the control latch). `vblank_every` sets the frame flag after
    that many status reads.
  - $80-$9F written: both controllers to keypad mode; $C0-$DF written: to joystick mode.
  - $E0-$FF written: SN76489 sound chip, modeled as its eight registers (three 10-bit tone
    periods, the noise control, four 4-bit attenuations) plus a log of every byte in `sound_log`.
  - $E0-$FF read: controller 1 when address bit 1 is clear ($FC), controller 2 when set ($FF).
    Encoding follows MAME's ColecoVision hand controller: joystick mode returns up/right/down/left
    in bits 0-3 and the left fire button in bit 6, keypad mode returns the keypad code in bits 0-3
    and the right fire (arm) button in bit 6, all active low; bits 4-5 read 1 and bit 7 reads 0.
"""

import sys

from z80_python import Z80CPU

BASE = 0x8000

KEYPAD_CODES = {"0": 0x0A, "1": 0x0D, "2": 0x07, "3": 0x0C, "4": 0x02, "5": 0x03, "6": 0x0E,
                "7": 0x05, "8": 0x01, "9": 0x0B, "#": 0x06, "*": 0x09}
JOY_BITS = {"up": 0x01, "right": 0x02, "down": 0x04, "left": 0x08}


class Controller:
    def __init__(self):
        self.directions = set()
        self.fire = False
        self.arm = False
        self.key = None

    def read(self, keypad_mode):
        value = 0x7F
        if keypad_mode:
            if self.key is not None:
                value &= 0x70 | KEYPAD_CODES[self.key]
            if self.arm:
                value &= ~0x40
        else:
            for d in self.directions:
                value &= ~JOY_BITS[d]
            if self.fire:
                value &= ~0x40
        return value & 0xFF


class ColecoSim:
    def __init__(self, path, vblank_every=0):
        data = open(path, "rb").read()
        if data[:2] not in (b"\x55\xaa", b"\xaa\x55"):
            raise ValueError("cartridge test bytes are %r, not $AA,$55 or $55,$AA" % data[:2])
        self.rom = bytearray(0x10000)
        self.rom[BASE:BASE + len(data)] = data[:0x8000]
        self.ram = bytearray(0x400)
        self.rom_writes = 0
        self.vram = bytearray(0x4000)
        self.regs = [0] * 8
        self.vdp_addr = 0
        self.vdp_latch = None
        self.read_ahead = 0
        self.status = 0
        self.status_reads = 0
        self.vblank_every = vblank_every
        self.keypad_mode = False
        self.controllers = [Controller(), Controller()]
        self.tone = [0, 0, 0]
        self.noise = 0
        self.attenuation = [0x0F, 0x0F, 0x0F, 0x0F]
        self.sound_latch = (0, 0)
        self.sound_log = []
        self.port_reads = []
        self.cpu = Z80CPU(self.read, self.write, read_port=self.in_port, write_port=self.out_port)
        self.cpu.pc = self.rom[0x800A] | (self.rom[0x800B] << 8)
        self.cpu.sp = 0x73B9

    # --- memory ----------------------------------------------------------------

    def read(self, addr):
        addr &= 0xFFFF
        if 0x6000 <= addr < 0x8000:
            return self.ram[addr & 0x3FF]
        return self.rom[addr]

    def write(self, addr, value):
        addr &= 0xFFFF
        if 0x6000 <= addr < 0x8000:
            self.ram[addr & 0x3FF] = value & 0xFF
        else:
            self.rom_writes += 1

    def __getitem__(self, addr):
        return self.read(addr)

    # --- I/O ports ---------------------------------------------------------------

    def in_port(self, port):
        port &= 0xFF
        self.port_reads.append(port)
        if 0xA0 <= port <= 0xBF:
            if port & 1:
                self.status_reads += 1
                if self.vblank_every and self.status_reads % self.vblank_every == 0:
                    self.status |= 0x80
                value = self.status
                self.status &= 0x1F
                self.vdp_latch = None
                return value
            value = self.read_ahead
            self.read_ahead = self.vram[self.vdp_addr]
            self.vdp_addr = (self.vdp_addr + 1) & 0x3FFF
            self.vdp_latch = None
            return value
        if port >= 0xE0:
            return self.controllers[1 if port & 2 else 0].read(self.keypad_mode)
        return 0xFF

    def out_port(self, port, value):
        port &= 0xFF
        value &= 0xFF
        if 0xA0 <= port <= 0xBF:
            if port & 1:
                if self.vdp_latch is None:
                    self.vdp_latch = value
                    return
                lo, hi = self.vdp_latch, value
                self.vdp_latch = None
                if hi & 0x80:
                    self.regs[hi & 7] = lo
                    return
                self.vdp_addr = lo | ((hi & 0x3F) << 8)
                if not hi & 0x40:
                    self.read_ahead = self.vram[self.vdp_addr]
                    self.vdp_addr = (self.vdp_addr + 1) & 0x3FFF
                return
            self.vram[self.vdp_addr] = value
            self.read_ahead = value
            self.vdp_addr = (self.vdp_addr + 1) & 0x3FFF
            self.vdp_latch = None
        elif 0x80 <= port <= 0x9F:
            self.keypad_mode = True
        elif 0xC0 <= port <= 0xDF:
            self.keypad_mode = False
        elif port >= 0xE0:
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

    def run(self, max_steps=5_000_000):
        cpu = self.cpu
        for _ in range(max_steps):
            pc = cpu.pc
            cpu.step()
            if cpu.pc == pc and self.read(pc) == 0xC3 and (self.read(pc + 1) | self.read(pc + 2) << 8) == pc:
                return (cpu.h << 8) | cpu.l
        raise RuntimeError("never reached the halt loop")

    # --- inspection helpers ---------------------------------------------------------

    def name_table(self):
        base = (self.regs[2] & 0x0F) * 0x400
        return bytes(self.vram[base:base + 32 * 24])

    def text_row(self, row):
        return self.name_table()[row * 32:(row + 1) * 32]

    def sprite(self, n):
        base = (self.regs[5] & 0x7F) * 0x80 + 4 * n
        return tuple(self.vram[base:base + 4])


if __name__ == "__main__":
    sim = ColecoSim(sys.argv[1])
    print(sim.run())
