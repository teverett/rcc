"""Runs a linked --target=6502 flat binary as an Oric-1/Atmos program on py65's 6502 core, for
tests/run_oric_rt_tests.sh.

Memory is all RAM except the 6522 VIA at $0300-$030F, which is modeled together with what the
Oric wires to it (Oric-1 48K schematic, drawing 8NO130; Oric Atmos manual chapter 11 and
appendix 5):

- Port A is the AY-3-8912's data bus and the printer data lines. CA2 drives the AY's BC1 and
  CB2 its BDIR, with BC2 tied high, so the AY decodes (BDIR, BC1) = (0,0) inactive, (0,1) read,
  (1,0) write, (1,1) latch address (AY-3-8910/8912 data manual, section 2.3). The model follows
  the PCR's CA2/CB2 manual-output modes (110 low, 111 high) and acts on the bus state whenever
  the PCR, port A or DDRA changes, as the AY does on levels. Writing or latching with port A not
  all outputs is an error.
- AY register 14 (I/O port A, an output while register 7 bit 6 is set) drives the keyboard
  columns. PB0-PB2 select the row; PB3 reads 1 when a key in `keys[row]` (a column bitmask)
  sits on a column driven low.
- PB4 is the printer strobe: the byte on port A when it goes low is appended to `printed`, and
  CA1's flag (IFR bit 1) is set when it goes high again if `printer_ack` is true.
- PB6 (cassette relay) and PB7 (cassette output) changes are logged in `relay_log` and
  `tape_out_log`; a test sets IFR bit 4 (CB1) itself to model a cassette input edge.
- IFR bits are cleared by writing 1s to them, as on the 6522.

With `irq` set, every `irq` instructions taken with the I flag clear stand in for the ROM's
keyboard-scan interrupt: the model latches AY register 14, writes a column pattern to it and
changes the PB0-PB2 row, as that handler does through the same lines. `irqs` counts them.

State a test can set or check:
  ay        the 16 AY registers; ay_log every (register, value) written
  keys      8 row bitmasks of keys held down
  printed, printer_ack, relay_log, tape_out_log
  via       VIA register contents by offset (0 ORB, 1 ORA, 2 DDRB, 3 DDRA, 12 PCR, 13 IFR)
  mem       the 64K memory; ret is main's return value
"""

from py65.devices.mpu6502 import MPU
from py65.memory import ObservableMemory

VIA = 0x0300
AY_MASKS = [0xFF, 0x0F, 0xFF, 0x0F, 0xFF, 0x0F, 0x1F, 0xFF, 0x1F, 0x1F, 0x1F, 0xFF, 0xFF, 0x0F, 0xFF, 0xFF]
IRQ_DISABLE = 0x04


def s16(v):
    return v - 0x10000 if v >= 0x8000 else v


class OricSim:
    def __init__(self, path, base=0x0600, irq=0):
        self.mem = ObservableMemory()
        self.mpu = MPU(memory=self.mem)
        data = open(path, "rb").read()
        for i, b in enumerate(data):
            self.mem[base + i] = b
        self.base = base
        self.irq = irq
        self.irqs = 0
        self.via = [0] * 16
        self.via[2] = 0xF7
        self.via[3] = 0xFF
        self.via[12] = 0xDD
        self.ay = [0] * 16
        self.ay[7] = 0x40
        self.ay[14] = 0xFF
        self.ay_addr = 0
        self.ay_log = []
        self.keys = [0] * 8
        self.printed = []
        self.printer_ack = True
        self.relay_log = []
        self.tape_out_log = []
        self.mem.subscribe_to_write(range(VIA, VIA + 16), self._via_write)
        self.mem.subscribe_to_read(range(VIA, VIA + 16), self._via_read)
        self._seed = 0x5A

    # --- AY bus ---

    def _bus_state(self):
        pcr = self.via[12]
        ca2 = (pcr >> 1) & 7
        cb2 = (pcr >> 5) & 7
        if ca2 < 6 or cb2 < 6:
            return None
        return (cb2 & 1, ca2 & 1)

    def _porta_pins(self):
        ddra = self.via[3]
        pins = (self.via[1] & ddra) | (~ddra & 0xFF)
        if self._bus_state() == (0, 1):
            pins = (self.via[1] & ddra) | (self.ay[self.ay_addr] & ~ddra & 0xFF)
        return pins

    def _ay_act(self):
        state = self._bus_state()
        if state in ((1, 0), (1, 1)) and self.via[3] != 0xFF:
            raise RuntimeError("AY bus driven with DDRA=$%02X" % self.via[3])
        if state == (1, 1):
            value = self.via[1]
            if value < 16:
                self.ay_addr = value
        elif state == (1, 0):
            value = self.via[1] & AY_MASKS[self.ay_addr]
            self.ay[self.ay_addr] = value
            self.ay_log.append((self.ay_addr, value))

    # --- port B ---

    def _sense(self):
        if self.via[2] & 0x07 != 0x07:
            return 0
        row = self.via[0] & 0x07
        low = (~self.ay[14] & 0xFF) if self.ay[7] & 0x40 else 0
        return 1 if self.keys[row] & low else 0

    def _orb_write(self, value):
        old = self.via[0]
        ddrb = self.via[2]
        self.via[0] = value
        if ddrb & 0x10:
            if old & 0x10 and not value & 0x10:
                self.printed.append(self._porta_pins())
            if not old & 0x10 and value & 0x10 and self.printer_ack:
                self.via[13] |= 0x02
        if ddrb & 0x40 and (old ^ value) & 0x40:
            self.relay_log.append(1 if value & 0x40 else 0)
        if ddrb & 0x80 and (old ^ value) & 0x80:
            self.tape_out_log.append(1 if value & 0x80 else 0)

    # --- VIA registers ---

    def _via_write(self, addr, value):
        reg = addr - VIA
        if reg == 0:
            self._orb_write(value)
        elif reg in (1, 15):
            self.via[1] = value
            self._ay_act()
        elif reg == 3:
            self.via[3] = value
            self._ay_act()
        elif reg == 12:
            self.via[12] = value
            self._ay_act()
        elif reg == 13:
            self.via[13] &= ~value & 0x7F
        else:
            self.via[reg] = value
        return None

    def _via_read(self, addr):
        reg = addr - VIA
        if reg == 0:
            ddrb = self.via[2]
            pins = self.via[0] & ddrb
            if not ddrb & 0x08:
                pins |= self._sense() << 3
            return pins
        if reg in (1, 15):
            return self._porta_pins()
        if reg == 13:
            return self.via[13] | (0x80 if self.via[13] & self.via[14] & 0x7F else 0)
        return self.via[reg]

    # --- ROM keyboard-scan interrupt stand-in ---

    def _rom_irq(self):
        self.irqs += 1
        self._seed = (self._seed * 73 + 41) & 0xFF
        pcr = self.via[12] & 0x11
        self.via[3] = 0xFF
        self.via[12] = pcr | 0xCC
        self.via[1] = 14
        self.via[12] = pcr | 0xEE
        self._ay_act()
        self.via[12] = pcr | 0xCC
        self.via[1] = self._seed
        self.via[12] = pcr | 0xEC
        self._ay_act()
        self.via[12] = pcr | 0xCC
        self.via[0] = (self.via[0] & 0xF8) | (self._seed & 7)

    # --- running ---

    def word(self, addr):
        return self.mem[addr] | (self.mem[addr + 1] << 8)

    def run(self, steps=20_000_000):
        mpu = self.mpu
        mpu.pc = self.base
        mpu.p &= ~IRQ_DISABLE & 0xFF
        for i in range(steps):
            if self.irq and i % self.irq == self.irq - 1 and not mpu.p & IRQ_DISABLE:
                self._rom_irq()
            pc = mpu.pc
            mpu.step()
            if mpu.pc == pc:
                self.ret = s16(self.word(2))
                return self.ret
        raise RuntimeError("simulator never reached the halt loop")
