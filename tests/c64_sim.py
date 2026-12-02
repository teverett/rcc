"""Runs a linked --target=6502 flat binary as a Commodore 64 program on py65's
6502 core, for tests/run_c64_rt_tests.sh.

The KERNAL ROM isn't distributed with this project, so each KERNAL call is a
model written from the Commodore 64 Programmer's Reference Guide (PRG) and the
KERNAL ROM disassembly: entry and exit registers, carry flag, and the work
area the real routine uses (SETLFS/SETNAM cells $B7-$BC, the logical file
tables LAT/FAT/SAT at $0259/$0263/$026D, the keyboard buffer KEYD at $0277
with its count NDX at $C6, the jiffy clock TIME at $A0-$A2, the default
channels DFLTN/DFLTO at $99/$9A, ST at $90, MEMSTR/MEMSIZ at $0281/$0283).

By default each call is trapped at its jump-table address ($FF81-$FFF3). With
`vectored=True` the jump table holds the real ROM's `JMP`/`JMP (vector)`
entries, the RAM vectors at $0314-$0333 hold the ROM's defaults (copied from
its table at $FD30), the calls are trapped at the ROM routine addresses those
point to, and the run fails as soon as a call goes through a vector the
program has overwritten. With `irq` set, an interrupt arrives every `irq`
instructions: it goes through CINV ($0314), advances the jiffy clock and,
while `typed` holds keys, decodes the next one through KEYLOG ($028F) into the
keyboard buffer, as the KERNAL's IRQ handler and SCNKEY do.

With `port=True`, $0000/$0001 are the 6510's on-chip I/O port rather than RAM
(Mapping the Commodore 64, locations 0 and 1): $0000 is the data direction
register, and a read of $0001 returns the output latch on the output bits and
the input lines on the input bits (LORAM/HIRAM/CHAREN pulled up, the cassette
switch sense 1 with no button pressed, the other lines 0, unless `port_inputs`
gives another value for the input lines). The port starts as
IOINIT leaves it ($2F, $37). The run fails if a KERNAL call is made with
HIRAM low (the KERNAL ROM switched out) or $D000-$DFFF is used with I/O
switched out.

$D000-$DFFF model the chips: VIC-II registers (raster, light pen and
collision registers from state below; collision registers clear on read),
SID (registers 0-24 write-only and logged, 25-28 from state below), CIA 1
(control-port lines, paddle selection, time-of-day latch) and CIA 2.

State a test can set or check:
  out       every byte written through CHROUT to the screen
  lines     lines the keyboard returns through CHRIN, in order
  typed     keys the IRQ puts in the keyboard buffer, in order
  disk      device 8's files, name -> bytearray (a PRG's first two bytes are its address)
  devices   serial device numbers that answer (default {8})
  iec       every low-level serial bus call as (name, A); iec_in: bytes ACPTR returns
  calls     every KERNAL call by name
  sid       last value written to each SID register; sid_log every (reg, value)
  potx/poty/osc3/env3, raster, lpx/lpy, collide/bgcollide
  joy1/joy2  control-port lines pulled low (C64_JOY_* bit layout)
  paddles   (port, 0 or 1) -> value
  tod       [hours, minutes, seconds, tenths] BCD; tod_log every TOD access
"""

from py65.devices.mpu6502 import MPU
from py65.memory import ObservableMemory

CARRY = 0x01
ZERO = 0x02

KERNAL = {
    0xFF81: "CINT", 0xFF84: "IOINIT", 0xFF87: "RAMTAS", 0xFF8A: "RESTOR", 0xFF8D: "VECTOR",
    0xFF90: "SETMSG", 0xFF93: "SECOND", 0xFF96: "TKSA", 0xFF99: "MEMTOP", 0xFF9C: "MEMBOT",
    0xFF9F: "SCNKEY", 0xFFA2: "SETTMO", 0xFFA5: "ACPTR", 0xFFA8: "CIOUT", 0xFFAB: "UNTLK",
    0xFFAE: "UNLSN", 0xFFB1: "LISTEN", 0xFFB4: "TALK", 0xFFB7: "READST", 0xFFBA: "SETLFS",
    0xFFBD: "SETNAM", 0xFFC0: "OPEN", 0xFFC3: "CLOSE", 0xFFC6: "CHKIN", 0xFFC9: "CHKOUT",
    0xFFCC: "CLRCHN", 0xFFCF: "CHRIN", 0xFFD2: "CHROUT", 0xFFD5: "LOAD", 0xFFD8: "SAVE",
    0xFFDB: "SETTIM", 0xFFDE: "RDTIM", 0xFFE1: "STOP", 0xFFE4: "GETIN", 0xFFE7: "CLALL",
    0xFFEA: "UDTIM", 0xFFED: "SCREEN", 0xFFF0: "PLOT", 0xFFF3: "IOBASE",
}
# The real ROM's jump-table targets: a direct routine address, or a RAM vector.
DIRECT = {
    "CINT": 0xFF5B, "IOINIT": 0xFDA3, "RAMTAS": 0xFD50, "RESTOR": 0xFD15, "VECTOR": 0xFD1A,
    "SETMSG": 0xFE18, "SECOND": 0xEDB9, "TKSA": 0xEDC7, "MEMTOP": 0xFE25, "MEMBOT": 0xFE34,
    "SCNKEY": 0xEA87, "SETTMO": 0xFE21, "ACPTR": 0xEE13, "CIOUT": 0xEDDD, "UNTLK": 0xEDEF,
    "UNLSN": 0xEDFE, "LISTEN": 0xED0C, "TALK": 0xED09, "READST": 0xFE07, "SETLFS": 0xFE00,
    "SETNAM": 0xFDF9, "SETTIM": 0xF6E4, "RDTIM": 0xF6DD, "UDTIM": 0xF69B, "SCREEN": 0xE505,
    "PLOT": 0xE50A, "IOBASE": 0xE500,
}
# RAM vectors at $0314-$0333 and their defaults (the ROM's RESTOR table at $FD30).
VECTORS = [
    ("CINV", 0x0314, 0xEA31), ("CBINV", 0x0316, 0xFE66), ("NMINV", 0x0318, 0xFE47),
    ("IOPEN", 0x031A, 0xF34A), ("ICLOSE", 0x031C, 0xF291), ("ICHKIN", 0x031E, 0xF20E),
    ("ICKOUT", 0x0320, 0xF250), ("ICLRCH", 0x0322, 0xF333), ("IBASIN", 0x0324, 0xF157),
    ("IBSOUT", 0x0326, 0xF1CA), ("ISTOP", 0x0328, 0xF6ED), ("IGETIN", 0x032A, 0xF13E),
    ("ICLALL", 0x032C, 0xF32F), ("USRCMD", 0x032E, 0xFE66), ("ILOAD", 0x0330, 0xF4A5),
    ("ISAVE", 0x0332, 0xF5ED),
]
VIA_VECTOR = {
    "OPEN": "IOPEN", "CLOSE": "ICLOSE", "CHKIN": "ICHKIN", "CHKOUT": "ICKOUT", "CLRCHN": "ICLRCH",
    "CHRIN": "IBASIN", "CHROUT": "IBSOUT", "STOP": "ISTOP", "GETIN": "IGETIN", "CLALL": "ICLALL",
}
# LOAD and SAVE jump directly to ROM code that then goes through ILOAD/ISAVE.
LOAD_SAVE = {"LOAD": (0xF49E, "ILOAD"), "SAVE": (0xF5DD, "ISAVE")}
KEYLOG, KEYLOG_DEFAULT = 0x028F, 0xEB48

# Zero page and page 2 cells (PRG memory map).
ST, DFLTN, DFLTO, LDTND = 0x90, 0x99, 0x9A, 0x98
STKEY, MSGFLG, NDX = 0x91, 0x9D, 0xC6
FNLEN, LA, SA, FA, FNADR = 0xB7, 0xB8, 0xB9, 0xBA, 0xBB
TIME = 0xA0
PNTR, TBLX = 0xD3, 0xD6
LAT, FAT, SAT, KEYD = 0x0259, 0x0263, 0x026D, 0x0277
MEMSTR, MEMSIZ, TIMOUT, XMAX = 0x0281, 0x0283, 0x0285, 0x0289

ROM_DEFAULT = {"MEMTOP": 0xA000, "MEMBOT": 0x0800}


class VectorClobbered(RuntimeError):
    pass


class C64Sim:
    def __init__(self, path, base=0x0801, vectored=False, irq=0, port=False, port_inputs=0x17):
        self.mem = ObservableMemory()
        self.mpu = MPU(memory=self.mem)
        data = open(path, "rb").read()
        for i, b in enumerate(data):
            self.mem[base + i] = b
        self.base = base
        self.vectored = vectored
        self.irq = irq
        self.port = port
        self.port_inputs = port_inputs
        self.out, self.lines, self.typed, self.calls = [], [], [], []
        self.pending_line = []
        self.disk = {}
        self.devices = {8}
        self.files = {}  # logical file number -> {"dev", "sa", "name", "write", "pos"}
        self.iec, self.iec_in = [], []
        self.sid, self.sid_log = {}, []
        self.potx = self.poty = self.osc3 = self.env3 = 0
        self.vic = {}
        self.raster = 0
        self.lpx = self.lpy = 0
        self.collide = self.bgcollide = 0
        self.cia1, self.cia2 = {0: 0x7F, 2: 0xFF, 3: 0x00}, {0: 0x97, 2: 0x3F}
        self.joy1 = self.joy2 = 0
        self.paddles = {}
        self.tod = [0x12, 0, 0, 0]
        self.tod_latch = None
        self.tod_log = []
        self.color_ram = {}
        self.ddr, self.latch = 0x2F, 0x37
        self.irqs = 0
        m = self.mem
        m[DFLTO] = 3
        m[XMAX] = 10
        m[0x0288] = 0x04
        self.put_word(MEMSTR, ROM_DEFAULT["MEMBOT"])
        self.put_word(MEMSIZ, ROM_DEFAULT["MEMTOP"])
        self.put_word(KEYLOG, KEYLOG_DEFAULT)
        for _, addr, default in VECTORS:
            self.put_word(addr, default)
        self.models = {}
        for addr, name in KERNAL.items():
            fn = getattr(self, name.lower())
            if not vectored:
                self.models[addr] = fn
            elif name in DIRECT:
                m[addr], m[addr + 1], m[addr + 2] = 0x4C, DIRECT[name] & 0xFF, DIRECT[name] >> 8
                self.models[DIRECT[name]] = fn
            elif name in LOAD_SAVE:
                target = LOAD_SAVE[name][0]
                m[addr], m[addr + 1], m[addr + 2] = 0x4C, target & 0xFF, target >> 8
                self.models[target] = fn
            else:
                vec = self.vec_info(VIA_VECTOR[name])
                m[addr], m[addr + 1], m[addr + 2] = 0x6C, vec[1] & 0xFF, vec[1] >> 8
                self.models[vec[2]] = fn
        m.subscribe_to_read(range(0xD000, 0xE000), self.io_read)
        m.subscribe_to_write(range(0xD000, 0xE000), self.io_write)
        if port:
            m.subscribe_to_read(range(0, 2), self.port_read)
            m.subscribe_to_write(range(0, 2), self.port_write)

    # --- helpers ---

    @staticmethod
    def vec_info(name):
        return next(v for v in VECTORS if v[0] == name)

    def word(self, addr):
        return self.mem[addr] | (self.mem[addr + 1] << 8)

    def put_word(self, addr, v):
        self.mem[addr], self.mem[addr + 1] = v & 0xFF, (v >> 8) & 0xFF

    def carry(self, on):
        if on:
            self.mpu.p |= CARRY
        else:
            self.mpu.p &= ~CARRY & 0xFF

    def carry_in(self):
        return self.mpu.p & CARRY != 0

    def error(self, code):
        self.mpu.a = code
        self.carry(True)

    def ok(self):
        self.carry(False)

    def _rts(self):
        mpu = self.mpu
        sp = mpu.sp
        lo = self.mem[0x100 + ((sp + 1) & 0xFF)]
        hi = self.mem[0x100 + ((sp + 2) & 0xFF)]
        mpu.sp = (sp + 2) & 0xFF
        mpu.pc = (((hi << 8) | lo) + 1) & 0xFFFF

    def check_vector(self, name):
        _, addr, default = self.vec_info(name)
        got = self.word(addr)
        if got != default:
            raise VectorClobbered("%s at $%04X was overwritten: $%04X instead of $%04X"
                                  % (name, addr, got, default))

    def file_name(self):
        n, addr = self.mem[FNLEN], self.word(FNADR)
        return "".join(chr(self.mem[addr + i]) for i in range(n))

    def lfn_slot(self, lfn):
        for i in range(self.mem[LDTND]):
            if self.mem[LAT + i] == lfn:
                return i
        return None

    def set_st(self, bits):
        self.mem[ST] = self.mem[ST] | bits

    # --- 6510 port ---

    def port_value(self):
        return ((self.latch & self.ddr) | (self.port_inputs & ~self.ddr)) & 0xFF

    def port_read(self, addr):
        return self.ddr if addr == 0 else self.port_value()

    def port_write(self, addr, value):
        if addr == 0:
            self.ddr = value
        else:
            self.latch = value
        return None

    def check_kernal_banked_in(self, what):
        if self.port and not self.port_value() & 0x02:
            raise RuntimeError("%s called with the KERNAL ROM switched out ($00 = $%02X, $01 reads $%02X)"
                               % (what, self.ddr, self.port_value()))

    def check_io_banked_in(self, addr):
        v = self.port_value()
        if self.port and not (v & 0x04 and v & 0x03):
            raise RuntimeError("I/O access at $%04X with I/O switched out ($01 reads $%02X)" % (addr, v))

    # --- memory-mapped chips ---

    def io_read(self, addr):
        self.check_io_banked_in(addr)
        if 0xD000 <= addr < 0xD400:
            reg = addr & 0x3F
            if reg == 0x11:
                return (self.vic.get(reg, 0x1B) & 0x7F) | (0x80 if self.raster > 255 else 0)
            if reg == 0x12:
                line = self.raster & 0xFF
                self.raster = (self.raster + 1) % 312
                return line
            if reg == 0x13:
                return self.lpx
            if reg == 0x14:
                return self.lpy
            if reg == 0x1E:
                v, self.collide = self.collide, 0
                return v
            if reg == 0x1F:
                v, self.bgcollide = self.bgcollide, 0
                return v
            if 0x20 <= reg <= 0x2E:
                return self.vic.get(reg, 0) | 0xF0
            return self.vic.get(reg, 0)
        if 0xD400 <= addr < 0xD800:
            reg = addr & 0x1F
            if reg == 0x19:
                return self.pot(0)
            if reg == 0x1A:
                return self.pot(1)
            if reg == 0x1B:
                return self.osc3
            if reg == 0x1C:
                return self.env3
            return 0
        if 0xD800 <= addr < 0xDC00:
            return self.color_ram.get(addr - 0xD800, 0) | 0xF0
        if 0xDC00 <= addr < 0xDD00:
            reg = addr & 0x0F
            if reg == 0x00:
                # Output bits drive the latch, input bits float high; a joystick pulls lines low.
                return (self.cia1[0] | (~self.cia1[2] & 0xFF)) & ~self.joy2 & 0xFF
            if reg == 0x01:
                return 0xFF & ~self.joy1
            if 0x08 <= reg <= 0x0B:
                return self.tod_read(reg)
            return self.cia1.get(reg, 0)
        if 0xDD00 <= addr < 0xDE00:
            return self.cia2.get(addr & 0x0F, 0)
        return 0

    def io_write(self, addr, value):
        self.check_io_banked_in(addr)
        if 0xD000 <= addr < 0xD400:
            self.vic[addr & 0x3F] = value
        elif 0xD400 <= addr < 0xD800:
            reg = addr & 0x1F
            self.sid[reg] = value
            self.sid_log.append((reg, value))
        elif 0xD800 <= addr < 0xDC00:
            self.color_ram[addr - 0xD800] = value & 0x0F
        elif 0xDC00 <= addr < 0xDD00:
            reg = addr & 0x0F
            if 0x08 <= reg <= 0x0B and not self.cia1.get(0x0F, 0) & 0x80:
                self.tod_write(reg, value)
            else:
                self.cia1[reg] = value
        elif 0xDD00 <= addr < 0xDE00:
            self.cia2[addr & 0x0F] = value
        return None

    def pot(self, which):
        # CIA 1 port A bits 6-7 (as outputs) select control port 1 (%01) or 2 (%10).
        sel = self.cia1[0] & self.cia1[2] & 0xC0
        port = {0x40: 1, 0x80: 2}.get(sel)
        if port is None:
            return 0xFF
        return self.paddles.get((port, which), 0xFF)

    def tod_read(self, reg):
        idx = {0x0B: 0, 0x0A: 1, 0x09: 2, 0x08: 3}[reg]
        self.tod_log.append(("r", reg))
        if reg == 0x0B:
            self.tod_latch = list(self.tod)
        src = self.tod_latch if self.tod_latch is not None else self.tod
        v = src[idx]
        if reg == 0x08:
            self.tod_latch = None
        return v

    def tod_write(self, reg, value):
        idx = {0x0B: 0, 0x0A: 1, 0x09: 2, 0x08: 3}[reg]
        self.tod_log.append(("w", reg))
        self.tod[idx] = value

    # --- console ---

    def chrout(self):
        c = self.mpu.a
        out = self.mem[DFLTO]
        if out != 3:
            lfn = self.current_file(out, write=True)
            if lfn is not None:
                f = self.files[lfn]
                self.disk.setdefault(f["name"], bytearray()).append(c)
            self.ok()
            return
        self.out.append(c)
        row, col = self.mem[TBLX], self.mem[PNTR]
        if c == 13:
            row, col = min(row + 1, 24), 0
        elif c == 147 or c == 19:
            row, col = 0, 0
        elif 32 <= c < 128 or 160 <= c:
            col += 1
            if col == 40:
                row, col = min(row + 1, 24), 0
        self.mem[TBLX], self.mem[PNTR] = row, col
        self.ok()

    def chrin(self):
        dev = self.mem[DFLTN]
        if dev == 0:
            if not self.pending_line:
                if not self.lines:
                    raise RuntimeError("CHRIN from the keyboard with no input left")
                self.pending_line = [ord(ch) for ch in self.lines.pop(0)] + [13]
            self.mpu.a = self.pending_line.pop(0)
        else:
            self.mpu.a = self.read_byte(self.current_file(dev, write=False))
        self.ok()

    def getin(self):
        dev = self.mem[DFLTN]
        if dev != 0:
            self.chrin()
            return
        n = self.mem[NDX]
        if n == 0:
            self.mpu.a = 0
        else:
            self.mpu.a = self.mem[KEYD]
            for i in range(n - 1):
                self.mem[KEYD + i] = self.mem[KEYD + i + 1]
            self.mem[NDX] = n - 1
        self.ok()

    def stop(self):
        # Z set when STKEY holds $7F (RUN/STOP down); then CLRCHN and an empty keyboard buffer.
        if self.mem[STKEY] == 0x7F:
            self.clrchn()
            self.mem[NDX] = 0
            self.mpu.a = 0
            self.mpu.p |= ZERO
        else:
            self.mpu.a = self.mem[STKEY]
            self.mpu.p &= ~ZERO & 0xFF

    def screen(self):
        self.mpu.x, self.mpu.y = 40, 25

    def plot(self):
        if self.carry_in():
            self.mpu.x, self.mpu.y = self.mem[TBLX], self.mem[PNTR]
        else:
            self.mem[TBLX], self.mem[PNTR] = self.mpu.x, self.mpu.y

    def readst(self):
        self.mpu.a = self.mem[ST]

    # --- system ---

    def settim(self):
        m = self.mem
        m[TIME + 2], m[TIME + 1], m[TIME] = self.mpu.a, self.mpu.x, self.mpu.y

    def rdtim(self):
        m = self.mem
        self.mpu.a, self.mpu.x, self.mpu.y = m[TIME + 2], m[TIME + 1], m[TIME]

    def udtim(self):
        t = (self.mem[TIME] << 16 | self.mem[TIME + 1] << 8 | self.mem[TIME + 2]) + 1
        if t >= 0x4F1A01:
            t = 0
        self.mem[TIME], self.mem[TIME + 1], self.mem[TIME + 2] = t >> 16, (t >> 8) & 0xFF, t & 0xFF

    def scnkey(self):
        if self.typed:
            if self.vectored:
                got = self.word(KEYLOG)
                if got != KEYLOG_DEFAULT:
                    raise VectorClobbered("KEYLOG at $028F was overwritten: $%04X instead of $%04X"
                                          % (got, KEYLOG_DEFAULT))
            n = self.mem[NDX]
            if n < self.mem[XMAX]:
                self.mem[KEYD + n] = self.typed.pop(0)
                self.mem[NDX] = n + 1

    def bounds(self, addr):
        if self.carry_in():
            self.mpu.x, self.mpu.y = self.mem[addr], self.mem[addr + 1]
        else:
            self.mem[addr], self.mem[addr + 1] = self.mpu.x, self.mpu.y

    def memtop(self):
        self.bounds(MEMSIZ)

    def membot(self):
        self.bounds(MEMSTR)

    def iobase(self):
        self.mpu.x, self.mpu.y = 0x00, 0xDC

    def setmsg(self):
        self.mem[MSGFLG] = self.mpu.a
        self.mpu.a = self.mem[ST]

    def settmo(self):
        self.mem[TIMOUT] = self.mpu.a

    def vector(self):
        table = self.mpu.x | (self.mpu.y << 8)
        for i in range(32):
            if self.carry_in():
                self.mem[table + i] = self.mem[0x0314 + i]
            else:
                self.mem[0x0314 + i] = self.mem[table + i]

    def restor(self):
        for _, addr, default in VECTORS:
            self.put_word(addr, default)

    def cint(self):
        self.mem[TBLX], self.mem[PNTR] = 0, 0
        self.out.append(147)

    def ioinit(self):
        self.ddr, self.latch = 0x2F, 0x37

    def ramtas(self):
        raise RuntimeError("RAMTAS clears pages 0, 2 and 3")

    # --- serial bus ---

    def _iec(self, name):
        self.iec.append((name, self.mpu.a))
        if name in ("LISTEN", "TALK") and self.mpu.a not in self.devices:
            self.set_st(0x80)

    def listen(self):
        self._iec("LISTEN")

    def second(self):
        self._iec("SECOND")

    def ciout(self):
        self._iec("CIOUT")

    def unlsn(self):
        self._iec("UNLSN")

    def talk(self):
        self._iec("TALK")

    def tksa(self):
        self._iec("TKSA")

    def untlk(self):
        self._iec("UNTLK")

    def acptr(self):
        self.mpu.a = self.iec_in.pop(0) if self.iec_in else 0
        self.iec.append(("ACPTR", self.mpu.a))
        if not self.iec_in:
            self.set_st(0x40)

    # --- logical files ---

    def setlfs(self):
        self.mem[LA], self.mem[FA], self.mem[SA] = self.mpu.a, self.mpu.x, self.mpu.y

    def setnam(self):
        self.mem[FNLEN] = self.mpu.a
        self.mem[FNADR], self.mem[FNADR + 1] = self.mpu.x, self.mpu.y

    def open(self):
        m = self.mem
        la, fa, sa = m[LA], m[FA], m[SA]
        n = m[LDTND]
        if self.lfn_slot(la) is not None:
            return self.error(2)
        if n >= 10:
            return self.error(1)
        m[ST] = 0
        if fa >= 4 and fa not in self.devices:
            return self.error(5)
        raw = self.file_name()
        name = raw.split(",")[0]
        write = sa == 1 or (",W" in raw.upper())
        if fa >= 4 and sa != 15 and not name:
            return self.error(8)
        m[LAT + n], m[FAT + n], m[SAT + n] = la, fa, sa | 0x60
        m[LDTND] = n + 1
        self.files[la] = {"dev": fa, "sa": sa, "name": name, "write": write, "pos": 0}
        if write and fa >= 4:
            self.disk[name] = bytearray()
        self.ok()

    def close(self):
        m = self.mem
        i = self.lfn_slot(self.mpu.a)
        if i is not None:
            n = m[LDTND]
            for t in (LAT, FAT, SAT):
                m[t + i] = m[t + n - 1]
            m[LDTND] = n - 1
        self.files.pop(self.mpu.a, None)
        self.ok()

    def current_file(self, dev, write):
        key = "out" if write else "in"
        return getattr(self, "chan_" + key, None)

    def chkin(self):
        la = self.mpu.x
        i = self.lfn_slot(la)
        if i is None:
            return self.error(3)
        f = self.files[la]
        if f["dev"] == 3 or (f["dev"] >= 4 and f["write"]):
            return self.error(6)
        self.mem[DFLTN] = f["dev"]
        self.chan_in = la
        self.ok()

    def chkout(self):
        la = self.mpu.x
        i = self.lfn_slot(la)
        if i is None:
            return self.error(3)
        f = self.files[la]
        if f["dev"] == 0 or (f["dev"] >= 4 and not f["write"]):
            return self.error(7)
        self.mem[DFLTO] = f["dev"]
        self.chan_out = la
        self.ok()

    def clrchn(self):
        self.mem[DFLTN], self.mem[DFLTO] = 0, 3
        self.chan_in = self.chan_out = None

    def clall(self):
        self.mem[LDTND] = 0
        self.files = {}
        self.clrchn()

    def read_byte(self, la):
        f = self.files.get(la)
        data = self.disk.get(f["name"]) if f else None
        if data is None:
            self.set_st(0x42)
            return 13
        if f["pos"] >= len(data):
            self.set_st(0x42)
            return 13
        c = data[f["pos"]]
        f["pos"] += 1
        if f["pos"] == len(data):
            self.set_st(0x40)
        return c

    def load(self):
        if self.vectored:
            self.check_vector("ILOAD")
        m = self.mem
        verify = self.mpu.a != 0
        fa, sa = m[FA], m[SA]
        m[ST] = 0
        if fa < 4:
            return self.error(9)
        if fa not in self.devices:
            return self.error(5)
        name = self.file_name()
        if not name:
            return self.error(8)
        data = self.disk.get(name)
        if data is None:
            return self.error(4)
        addr = data[0] | (data[1] << 8) if sa != 0 else self.mpu.x | (self.mpu.y << 8)
        for i, b in enumerate(data[2:]):
            if verify:
                if m[addr + i] != b:
                    self.set_st(0x10)
            else:
                m[addr + i] = b
        end = addr + len(data) - 2
        self.mpu.x, self.mpu.y = end & 0xFF, end >> 8
        self.ok()

    def save(self):
        if self.vectored:
            self.check_vector("ISAVE")
        m = self.mem
        fa = m[FA]
        start = self.word(self.mpu.a)
        end = self.mpu.x | (self.mpu.y << 8)
        m[ST] = 0
        if fa < 4:
            return self.error(9)
        if fa not in self.devices:
            return self.error(5)
        name = self.file_name()
        if not name:
            return self.error(8)
        self.disk[name] = bytearray([start & 0xFF, start >> 8] + [m[a] for a in range(start, end)])
        self.ok()

    # --- run ---

    def interrupt(self):
        self.irqs += 1
        if self.vectored:
            self.check_vector("CINV")
        self.udtim()
        self.scnkey()

    def run(self, steps=3_000_000):
        mpu = self.mpu
        mpu.pc = self.base
        self.chan_in = self.chan_out = None
        for i in range(steps):
            if self.irq and i % self.irq == self.irq - 1 and not (mpu.p & 0x04):
                self.interrupt()
            pc = mpu.pc
            if pc in self.models:
                self.check_kernal_banked_in("$%04X" % pc)
                fn = self.models[pc]
                self.calls.append(fn.__name__.upper())
                fn()
                self._rts()
                continue
            if pc >= 0xE000:
                self.check_kernal_banked_in("$%04X" % pc)
                if self.vectored and pc in KERNAL:
                    name = KERNAL[pc]
                    if name in VIA_VECTOR:
                        self.check_vector(VIA_VECTOR[name])
                else:
                    raise RuntimeError("jumped to unmodeled KERNAL address $%04X" % pc)
            mpu.step()
            if mpu.pc == pc:
                v = self.mem[2] | (self.mem[3] << 8)
                return v - 0x10000 if v >= 0x8000 else v
        raise RuntimeError("simulator never reached the halt loop")
