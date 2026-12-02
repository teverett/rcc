"""Runs a linked --target=6809 flat binary as a TRS-80 Color Computer (CoCo 1/2) program on
tests/m6809_cpu.py, for tests/run_coco_rt_tests.sh.

The program is loaded at $3000 and entered there, as Color BASIC's LOADM/EXEC leaves it. No
BASIC ROM is present; the machine state BASIC leaves behind is modeled instead:

  - PIA0 ($FF00-$FF03, mirrored to $FF1F): port A all inputs, port B all outputs (driving $FF),
    CRA $34 and CRB $35 (data registers selected, CA2/CB2 outputs low, field-sync IRQ enabled).
  - PIA1 ($FF20-$FF23, mirrored to $FF3F): port A bits 7-1 output (DAC and RS-232 out), port B
    bits 7-3 output (VDG mode), CRA $34, CRB $34 (CB2 low, so sound is disabled).
  - SAM ($FFC0-$FFDF): V2-V0 = 0 and F6-F0 = 2, the text screen at $0400.
  - The text screen filled with $60 (normal-video spaces).
  - CC with IRQ unmasked; when `irq_every` is nonzero an IRQ is raised every that many
    instructions, serviced by a stand-in for BASIC's handler at $0100 that reads $FF02 (which
    acknowledges the field-sync interrupt on real hardware) and returns with RTI.

Each PIA data/DDR address is selected by its control register's bit 2, as on the 6821. Reads
of port A on PIA0 combine the keyboard matrix (keys in `keys`, as (row, col), held while
`key_window` allows), the fire buttons in `buttons` (0 right on bit 0, 1 left on bit 1) and the
joystick comparator on bit 7: high when `joy[axis] >= DAC level`, with the axis chosen by
PIA0's CA2 (SEL1) and CB2 (SEL2). $8000-$FEFF is read-only, as the ROM area is.
"""

from m6809_cpu import CPU6809, I

BASE = 0x3000
IRQ_HANDLER = 0x0100


class PIA:
    def __init__(self, ddra, cra, ddrb, crb, ora=0, orb=0):
        self.ddr = [ddra, ddrb]
        self.cr = [cra, crb]
        self.out = [ora, orb]

    def ctrl_line(self, side):
        cr = self.cr[side]
        if (cr & 0x30) == 0x30:
            return 1 if cr & 0x08 else 0
        return None


class CocoSim:
    def __init__(self, path, irq_every=0):
        self.mem = bytearray(0x10000)
        self.pia0 = PIA(0x00, 0x34, 0xFF, 0x35, orb=0xFF)
        self.pia1 = PIA(0xFE, 0x34, 0xF8, 0x34, ora=0x02)
        self.sam_v = 0
        self.sam_f = 2
        self.keys = set()
        self.key_window = None
        self.buttons = set()
        self.joy = [32, 32, 32, 32]
        self.dac_writes = []
        self.rom_writes = 0
        self.irq_every = irq_every
        self.irqs = 0
        for a in range(0x0400, 0x0600):
            self.mem[a] = 0x60
        self.mem[IRQ_HANDLER:IRQ_HANDLER + 4] = bytes([0xB6, 0xFF, 0x02, 0x3B])
        self.mem[0xFFF8] = IRQ_HANDLER >> 8
        self.mem[0xFFF9] = IRQ_HANDLER & 0xFF
        with open(path, "rb") as f:
            data = f.read()
        self.mem[BASE:BASE + len(data)] = data
        self.cpu = CPU6809(self.read, self.write)
        self.cpu.pc = BASE
        self.cpu.cc = 0x40

    # --- derived hardware state ----------------------------------------------------------

    def mux(self):
        sel1 = self.pia0.ctrl_line(0) or 0
        sel2 = self.pia0.ctrl_line(1) or 0
        return sel1 | (sel2 << 1)

    def dac(self):
        return (self.pia1.out[0] & self.pia1.ddr[0]) >> 2

    def sound_enabled(self):
        return self.pia1.ctrl_line(1) == 1

    def vdg(self):
        return self.pia1.out[1] & self.pia1.ddr[1] & 0xF8

    def screen_byte(self, row, col):
        return self.mem[0x0400 + row * 32 + col]

    def keys_held(self):
        if self.key_window is not None:
            start, end = self.key_window
            if not (start <= self.cpu.icount < end):
                return set()
        return self.keys

    def port0a_input(self):
        columns = (self.pia0.out[1] & self.pia0.ddr[1]) | (~self.pia0.ddr[1] & 0xFF)
        rows = 0x7F
        for row, col in self.keys_held():
            if not columns & (1 << col):
                rows &= ~(1 << row)
        for b in self.buttons:
            rows &= ~(1 << b)
        if self.joy[self.mux()] >= self.dac():
            rows |= 0x80
        return rows & 0xFF

    # --- bus -----------------------------------------------------------------------------

    def _pia(self, addr):
        if 0xFF00 <= addr <= 0xFF1F:
            return self.pia0, addr & 3, 0
        if 0xFF20 <= addr <= 0xFF3F:
            return self.pia1, addr & 3, 1
        return None, 0, 0

    def read(self, addr):
        pia, reg, which = self._pia(addr)
        if pia is None:
            return self.mem[addr]
        side = reg >> 1
        if reg & 1:
            return pia.cr[side]
        if not pia.cr[side] & 0x04:
            return pia.ddr[side]
        if which == 0 and side == 0:
            ext = self.port0a_input()
        elif which == 0:
            ext = 0xFF
        elif side == 0:
            ext = 0x00
        else:
            ext = 0x04
        return (pia.out[side] & pia.ddr[side]) | (ext & ~pia.ddr[side] & 0xFF)

    def write(self, addr, value):
        pia, reg, which = self._pia(addr)
        if pia is not None:
            side = reg >> 1
            if reg & 1:
                pia.cr[side] = (pia.cr[side] & 0xC0) | (value & 0x3F)
            elif not pia.cr[side] & 0x04:
                pia.ddr[side] = value
            else:
                pia.out[side] = value
                if which == 1 and side == 0:
                    self.dac_writes.append((self.dac(), self.sound_enabled()))
            return
        if 0xFFC0 <= addr <= 0xFFDF:
            bit = (addr - 0xFFC0) >> 1
            on = addr & 1
            if bit < 3:
                self.sam_v = (self.sam_v & ~(1 << bit)) | (on << bit)
            elif bit < 10:
                b = bit - 3
                self.sam_f = (self.sam_f & ~(1 << b)) | (on << b)
            return
        if 0x8000 <= addr <= 0xFEFF:
            self.rom_writes += 1
            return
        self.mem[addr] = value

    # --- execution -----------------------------------------------------------------------

    def run(self, limit=3_000_000):
        cpu = self.cpu
        for _ in range(limit):
            pc = cpu.pc
            cpu.step()
            if cpu.pc == pc:
                d = cpu.d
                return d - 0x10000 if d & 0x8000 else d
            if self.irq_every and cpu.icount % self.irq_every == 0 and not cpu.cc & I:
                cpu.irq()
                self.irqs += 1
        raise RuntimeError("program never reached the halt loop")
