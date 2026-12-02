"""A 16K ZX81 model for running rcc --target=z80-zx81 images on z80-python.

Zx81Sim(path) loads a linked `--format=raw` image at `base` and enters it the way BASIC's USR
does: CALLed from ROM with BASIC's own stack, IY = $4000 (system variables), I = $1E, and IX
holding the ROM display routine's resume address while SLOW mode is running. run() steps the CPU
until the program RETs to that ROM caller and returns BC, the value USR gives back to BASIC.

Memory follows the nocash ZX81 specification's 16K RAM-pack map: RAM at $4000-$7FFF and nothing
else writable. An opcode fetch outside $4000-$7FFF fails the run: the ROM's own routines are not
modelled (only the entry points below are), and the hardware turns opcode fetches from
$8000-$FFFF into video output.

System variables are set up as BASIC leaves them with an empty program: D_FILE at $407D, either
expanded (24 lines of 32 spaces) or collapsed (25 NEWLINEs), VARS right after it, RAMTOP as
given, CDFLAG bit 6 and 7 set for SLOW mode or clear for FAST.

ROM entry points are stand-ins for the routines in Logan and O'Hara's ROM disassembly:
  - FAST ($0F23) clears CDFLAG bits 7 and 6 and stops the display.
  - SLOW ($0F2B) sets CDFLAG bits 6 and 7, starts the display and loads IX with $0281, as
    DISPLAY-3's `POP IX` does.
  - COPY ($0869) records the top 22 display rows as text in `copies`.
While the display runs, every `frame_steps` instructions stand for one frame: the NMI handler's
`JP (IX)` requires IX to still hold $0281/$028F and A' to be untouched (a run that changed either
fails, as it would crash the real machine), FRAMES is decremented, and the display file is
recorded as text in `frames`.

Keyboard reads (port $FE) answer from `keys`, a set of (half_row, bit) pairs held down.
"""

import sys

from z80_python import Z80CPU

ROM_FAST = 0x0F23
ROM_SLOW = 0x0F2B
ROM_COPY = 0x0869
USR_RETURN = 0x0E00
DISPLAY_IX = (0x0281, 0x028F)
DFILE = 0x407D
NEWLINE = 0x76

SV_RAMTOP = 0x4004
SV_D_FILE = 0x400C
SV_VARS = 0x4010
SV_E_LINE = 0x4014
SV_FRAMES = 0x4034
SV_CDFLAG = 0x403B

CHARSET = (" ##########\"#$:?()><=+-*/;,.0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ")


class SimError(Exception):
    pass


def code_to_char(code):
    return CHARSET[code & 0x3F]


class Zx81Sim:
    def __init__(self, path, base=0x6000, slow=True, collapsed=False, ramtop=0x6000,
                 keys=(), frame_steps=400):
        data = open(path, "rb").read()
        if base < 0x4000 or base + len(data) > 0x8000:
            raise SimError(f"image ${base:04X}+{len(data)} doesn't fit in RAM below $8000")
        self.ram = bytearray(0x10000)
        self.ram[base:base + len(data)] = data
        self.keys = set(keys)
        self.frame_steps = frame_steps
        self.frames = []
        self.copies = []
        self.port_writes = []
        self.bad_writes = []

        p = DFILE
        self.ram[p] = NEWLINE
        p += 1
        for _ in range(24):
            if not collapsed:
                p += 32
            self.ram[p] = NEWLINE
            p += 1
        self.dfile_end = p
        self.ram[p] = 0x80
        self._word(SV_D_FILE, DFILE)
        self._word(SV_VARS, p)
        self._word(SV_E_LINE, p + 1)
        self._word(SV_RAMTOP, ramtop)
        self._word(SV_FRAMES, 0xFFFF)
        self.ram[SV_CDFLAG] = 0xC0 if slow else 0x00
        self.display_on = slow

        self.cpu = Z80CPU(self.read, self.write, read_port=self.in_port, write_port=self.out_port)
        self.cpu.iy = 0x4000
        self.cpu.i = 0x1E
        self.cpu.ix = DISPLAY_IX[0]
        self.cpu.af_ = 0x1234
        self.alt_af = self.cpu.af_
        self.cpu.sp = ramtop - 2
        self._push(USR_RETURN)
        self.cpu.pc = base

    def _word(self, addr, value):
        self.ram[addr] = value & 0xFF
        self.ram[addr + 1] = (value >> 8) & 0xFF

    def word(self, addr):
        return self.ram[addr] | (self.ram[addr + 1] << 8)

    def _push(self, value):
        self.cpu.sp = (self.cpu.sp - 2) & 0xFFFF
        self._word(self.cpu.sp, value)

    def _ret(self):
        self.cpu.pc = self.word(self.cpu.sp)
        self.cpu.sp = (self.cpu.sp + 2) & 0xFFFF

    def read(self, addr):
        if 0x4000 <= addr < 0x8000:
            return self.ram[addr]
        return 0xFF

    def write(self, addr, value):
        if 0x4000 <= addr < 0x8000:
            self.ram[addr] = value
        else:
            self.bad_writes.append((addr, value))

    def in_port(self, port):
        if port & 0xFF == 0xFE:
            value = 0xFF
            for row in range(8):
                if not (port >> 8) & (1 << row):
                    for r, bit in self.keys:
                        if r == row:
                            value &= ~(1 << bit) & 0xFF
            return value
        if port & 0xFF == 0xFB:
            return 0xFF
        return 0xFF

    def out_port(self, port, value):
        self.port_writes.append((port & 0xFF, value))

    def screen(self, rows=24):
        lines = []
        p = self.word(SV_D_FILE) + 1
        for _ in range(rows):
            line = ""
            while self.ram[p] != NEWLINE:
                line += code_to_char(self.ram[p])
                p += 1
            lines.append(line)
            p += 1
        return lines

    def _frame(self):
        if self.cpu.ix not in DISPLAY_IX:
            raise SimError(f"NMI JP (IX) with IX=${self.cpu.ix:04X} at pc=${self.cpu.pc:04X}")
        if self.cpu.af_ != self.alt_af:
            raise SimError(f"A'F' changed to ${self.cpu.af_:04X} while the display was running")
        frames = self.word(SV_FRAMES)
        frames = 0x8000 | ((frames - 1) & 0x7FFF)
        self._word(SV_FRAMES, frames)
        self.cpu.ix = DISPLAY_IX[1]
        self.frames.append(self.screen())

    def run(self, max_steps=5_000_000):
        steps = 0
        while steps < max_steps:
            pc = self.cpu.pc
            if pc == USR_RETURN:
                return (self.cpu.b << 8) | self.cpu.c
            if pc == ROM_FAST:
                self.display_on = False
                self.ram[SV_CDFLAG] &= 0x3F
                self._ret()
                continue
            if pc == ROM_SLOW:
                self.ram[SV_CDFLAG] |= 0xC0
                if not self.display_on:
                    self.display_on = True
                    self.cpu.ix = DISPLAY_IX[0]
                self._ret()
                continue
            if pc == ROM_COPY:
                self.copies.append(self.screen(22))
                self._ret()
                continue
            if not 0x4000 <= pc < 0x8000:
                raise SimError(f"opcode fetch from ${pc:04X}")
            self.cpu.step()
            steps += 1
            if self.bad_writes:
                raise SimError(f"write outside RAM: {self.bad_writes[0]!r} at pc=${pc:04X}")
            if self.display_on and steps % self.frame_steps == 0:
                self._frame()
        raise SimError("step limit exceeded")


if __name__ == "__main__":
    sim = Zx81Sim(sys.argv[1])
    print(sim.run())
