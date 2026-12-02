"""Runs a linked --target=5200 flat binary as an Atari 5200 cartridge on py65's 6502 core, for
tests/run_atari5200_rt_tests.sh.

The 5200 BIOS ROM isn't distributed with this project, so its effects are modeled from Dan
Boris's commented disassembly of the 4-port BIOS:

  - The state it leaves when it jumps to the cartridge: zero page and the chip registers
    cleared, the six RAM vectors at $0200-$020B, SDLSTL/SDLSTH = $2000, SDMCTL = $22,
    COLOR1 = $0F, SKCTL = 2.
  - Its VBLANK handler, run every `vbi` instructions: RTCLOK ($01/$02) and ATRACT ($04)
    advance; unless CRITIC ($03) is set, SDLSTL/SDLSTH/SDMCTL go to ANTIC, PCOLR0-COLOR4
    ($08-$10) go to GTIA COLPM0-COLBK (altered by RTCLOK's high byte while ATRACT bit 7 is
    set), POT0-7 go to PADDL0-7 ($11-$18) and the pot scan restarts.

Hardware registers whose read and write sides differ are modeled separately. Writes to GTIA,
ANTIC and POKEY are recorded in `gtia`, `antic` and `pokey` (address -> last value). Reads
return: TRIG0-3 from `trig` (controllers whose bottom button is held); POT0-7 counting up
since the last POTGO at one step per `POT_RATE` instructions until they reach `pots`; KBCODE
the last key scanned on the controller CONSOL selects; SKSTAT bit 2 clear while that
controller holds a key in `keys` and bit 3 clear while it is in `top`.

The cartridge window $4000-$BFFF is read-only, as on the real console.
"""

from py65.devices.mpu6502 import MPU
from py65.memory import ObservableMemory

BASE = 0x8000
ROM_START, ROM_END = 0x4000, 0xC000
POT_RATE = 8
SCAN_RANGE = 228

KEY_CODES = [None, 11, 0, 10, 14, 9, 8, 7, 13, 6, 5, 4, 12, 3, 2, 1]

GTIA, ANTIC, POKEY = 0xC000, 0xD400, 0xE800
TRIG0, COLPM0, CONSOL = 0xC010, 0xC012, 0xC01F
DMACTL, DLISTL, DLISTH = 0xD400, 0xD402, 0xD403
KBCODE, POTGO, SKSTAT = 0xE809, 0xE80B, 0xE80F


class Atari5200Sim:
    def __init__(self, path, vbi=2000):
        self.mem = ObservableMemory()
        self.mpu = MPU(memory=self.mem)
        self.vbi = vbi
        self.vbis = 0
        self.icount = 0
        self.potgo_at = 0
        self.gtia, self.antic, self.pokey = {}, {}, {}
        self.trig = set()
        self.pots = [SCAN_RANGE] * 8
        self.keys = {}
        self.top = set()
        self.kbcode = 0

        with open(path, "rb") as f:
            data = f.read()
        for i, b in enumerate(data):
            self.mem._subject[BASE + i] = b

        self.mem.subscribe_to_write(range(ROM_START, ROM_END), self._rom_write)
        self.mem.subscribe_to_write(range(GTIA, GTIA + 0x20), self._gtia_write)
        self.mem.subscribe_to_write(range(ANTIC, ANTIC + 0x10), self._antic_write)
        self.mem.subscribe_to_write(range(POKEY, POKEY + 0x10), self._pokey_write)
        self.mem.subscribe_to_read(range(TRIG0, TRIG0 + 4), self._trig_read)
        self.mem.subscribe_to_read(range(POKEY, POKEY + 8), self._pot_read)
        self.mem.subscribe_to_read([KBCODE], self._kbcode_read)
        self.mem.subscribe_to_read([SKSTAT], self._skstat_read)

        for addr, value in zip(range(0x0200, 0x020C),
                               [0x03, 0xFC, 0xB8, 0xFC, 0xB2, 0xFC, 0xA1, 0xFE, 0x02, 0xFD, 0xB2, 0xFC]):
            self.mem[addr] = value
        self.mem[0x05], self.mem[0x06], self.mem[0x07] = 0x00, 0x20, 0x22
        self.mem[0x0D] = 0x0F
        self.pokey[SKSTAT] = 2
        self.gtia[CONSOL] = 0

    def _rom_write(self, addr, value):
        return self.mem._subject[addr]

    def _gtia_write(self, addr, value):
        self.gtia[addr] = value
        if addr == CONSOL:
            held = self.keys.get(value & 3)
            if held is not None:
                self._latch(held)

    def _antic_write(self, addr, value):
        self.antic[addr] = value

    def _pokey_write(self, addr, value):
        self.pokey[addr] = value
        if addr == POTGO:
            self.potgo_at = self.icount

    def _trig_read(self, addr):
        return 0 if addr - TRIG0 in self.trig else 1

    def _pot_read(self, addr):
        if not self.gtia.get(CONSOL, 0) & 4:
            return SCAN_RANGE
        return min(self.pots[addr - POKEY], (self.icount - self.potgo_at) // POT_RATE)

    def selected(self):
        return self.gtia.get(CONSOL, 0) & 3

    def _latch(self, key):
        self.kbcode = 0x21 | (KEY_CODES.index(key) << 1)

    def press(self, stick, key):
        self.keys[stick] = key
        if stick == self.selected():
            self._latch(key)

    def release(self, stick):
        self.keys.pop(stick, None)

    def _kbcode_read(self, addr):
        return self.kbcode

    def _skstat_read(self, addr):
        value = 0xFF
        if self.selected() in self.keys:
            value &= ~4
        if self.selected() in self.top:
            value &= ~8
        return value & 0xFF

    def vblank(self):
        self.vbis += 1
        m = self.mem
        m[0x02] = (m[0x02] + 1) & 0xFF
        if m[0x02] == 0:
            m[0x04] = (m[0x04] + 1) & 0xFF
            m[0x01] = (m[0x01] + 1) & 0xFF
        if m[0x03]:
            return
        self.antic[DLISTH] = m[0x06]
        self.antic[DLISTL] = m[0x05]
        self.antic[DMACTL] = m[0x07]
        attract = m[0x04]
        if attract & 0x80:
            attract = 0x80
            m[0x04] = attract
        for i in range(9):
            value = m[0x08 + i]
            if attract >= 0x80:
                value = (value ^ m[0x01]) & 0xF6
            self.gtia[COLPM0 + i] = value
        for i in range(8):
            m[0x11 + i] = self._pot_read(POKEY + i)
        self.potgo_at = self.icount

    def color(self, index):
        return self.gtia.get(COLPM0 + index, 0)

    def screen_row(self, row):
        return bytes(self.mem[0x3C00 + row * 40 + i] for i in range(40))

    def run(self, steps=3000000):
        self.mpu.pc = BASE
        for _ in range(steps):
            pc = self.mpu.pc
            self.mpu.step()
            self.icount += 1
            if self.vbi and self.icount % self.vbi == 0:
                self.vblank()
            if self.mpu.pc == pc:
                value = self.mem[0x22] | (self.mem[0x23] << 8)
                return value - 0x10000 if value >= 0x8000 else value
        raise RuntimeError("program never reached the halt loop")
