"""Runs a linked --target=6502 flat binary as a Commodore VIC-20 program on py65's
6502 core, for tests/run_vic20_rt_tests.sh.

The KERNAL ROM isn't distributed with this project, so each KERNAL call is a
model written from the VIC-20 Programmer's Reference Guide and Lee Davison's
commented VIC-20 ROM disassembly: entry and exit registers, carry flag, and the
work area the real routine uses (SETLFS/SETNAM cells $B7-$BC, the logical file
tables LAT/FAT/SAT at $0259/$0263/$026D, the keyboard buffer KEYD at $0277 with
its count NDX at $C6, the jiffy clock TIME at $A0-$A2, the default channels
DFLTN/DFLTO at $99/$9A, ST at $90, MEMSTR/MEMHIGH at $0281/$0283).

By default each call is trapped at its jump-table address ($FF8A-$FFF3; the
VIC-20 has no CINT/IOINIT/RAMTAS entries, and a JSR to $FF81-$FF87 fails the
run). With `vectored=True` the jump table holds the real ROM's `JMP`/`JMP
(vector)` entries, the RAM vectors at $0314-$0333 hold the ROM's defaults (its
table at $FD6D), the calls are trapped at the ROM routine addresses those point
to, and the run fails as soon as a call goes through a vector the program has
overwritten. With `irq` set, an interrupt arrives every `irq` instructions: it
goes through CINV ($0314), advances the jiffy clock and, while `typed` holds
keys, decodes the next one through KEYLOG ($028F) into the keyboard buffer, as
the KERNAL's IRQ handler and SCNKEY do.

With `unexpanded=True` (the default) memory is an unexpanded VIC-20's: RAM at
$0000-$03FF and $1000-$1FFF, the screen at $1E00, color RAM at $9600, the
program loaded at $1001 and required to end by $1E00; reads of $0400-$0FFF and
$2000-$7FFF return the high byte of the address (the last byte on the bus) and
writes there are lost (`lost_writes`). `unexpanded=False` is a machine with
24K of expansion RAM ($1000-$7FFF): BASIC and the program at $1201, the screen
at $1000, color RAM at $9400.

$9000-$900F model the VIC (raster, light pen and paddle registers from state
below; every write logged), $9110-$911F VIA 1 and $9120-$912F VIA 2 (joystick
lines; VIA 2 port B reads the right/paddle-Y-fire line only on bits its DDR
makes inputs, and the latch on the rest), $9400-$97FF the 4-bit color RAM.

State a test can set or check:
  out       every byte written through CHROUT to the screen
  lines     lines the keyboard returns through CHRIN, in order
  typed     keys the IRQ puts in the keyboard buffer, in order
  disk      device 8's files, name -> bytearray (a PRG's first two bytes are its address)
  devices   serial device numbers that answer (default {8})
  iec       every low-level serial bus call as (name, A); iec_in: bytes ACPTR returns
  calls     every KERNAL call by name
  vic       last value written to each VIC register; vic_log every (reg, value)
  raster, lpx/lpy, potx/poty
  joy       joystick lines pulled low (V20_JOY_* bit layout)
  sei_log   every VIA 2 port B read as (DDRB, I flag set)
"""

from py65.devices.mpu6502 import MPU
from py65.memory import ObservableMemory

CARRY = 0x01
ZERO = 0x02
IFLAG = 0x04

KERNAL = {
    0xFF8A: "RESTOR", 0xFF8D: "VECTOR", 0xFF90: "SETMSG", 0xFF93: "SECOND", 0xFF96: "TKSA",
    0xFF99: "MEMTOP", 0xFF9C: "MEMBOT", 0xFF9F: "SCNKEY", 0xFFA2: "SETTMO", 0xFFA5: "ACPTR",
    0xFFA8: "CIOUT", 0xFFAB: "UNTLK", 0xFFAE: "UNLSN", 0xFFB1: "LISTEN", 0xFFB4: "TALK",
    0xFFB7: "READST", 0xFFBA: "SETLFS", 0xFFBD: "SETNAM", 0xFFC0: "OPEN", 0xFFC3: "CLOSE",
    0xFFC6: "CHKIN", 0xFFC9: "CHKOUT", 0xFFCC: "CLRCHN", 0xFFCF: "CHRIN", 0xFFD2: "CHROUT",
    0xFFD5: "LOAD", 0xFFD8: "SAVE", 0xFFDB: "SETTIM", 0xFFDE: "RDTIM", 0xFFE1: "STOP",
    0xFFE4: "GETIN", 0xFFE7: "CLALL", 0xFFEA: "UDTIM", 0xFFED: "SCREEN", 0xFFF0: "PLOT",
    0xFFF3: "IOBASE",
}
# The real ROM's jump-table targets: a direct routine address, or a RAM vector.
DIRECT = {
    "RESTOR": 0xFD52, "VECTOR": 0xFD57, "SETMSG": 0xFE66, "SECOND": 0xEEC0, "TKSA": 0xEECE,
    "MEMTOP": 0xFE73, "MEMBOT": 0xFE82, "SCNKEY": 0xEB1E, "SETTMO": 0xFE6F, "ACPTR": 0xEF19,
    "CIOUT": 0xEEE4, "UNTLK": 0xEEF6, "UNLSN": 0xEF04, "LISTEN": 0xEE17, "TALK": 0xEE14,
    "READST": 0xFE57, "SETLFS": 0xFE50, "SETNAM": 0xFE49, "SETTIM": 0xF767, "RDTIM": 0xF760,
    "UDTIM": 0xF734, "SCREEN": 0xE505, "PLOT": 0xE50A, "IOBASE": 0xE500,
}
# RAM vectors at $0314-$0333 and their defaults (the ROM's RESTOR table at $FD6D).
VECTORS = [
    ("CINV", 0x0314, 0xEABF), ("CBINV", 0x0316, 0xFED2), ("NMINV", 0x0318, 0xFEAD),
    ("IOPEN", 0x031A, 0xF40A), ("ICLOSE", 0x031C, 0xF34A), ("ICHKIN", 0x031E, 0xF2C7),
    ("ICKOUT", 0x0320, 0xF309), ("ICLRCN", 0x0322, 0xF3F3), ("IBASIN", 0x0324, 0xF20E),
    ("IBSOUT", 0x0326, 0xF27A), ("ISTOP", 0x0328, 0xF770), ("IGETIN", 0x032A, 0xF1F5),
    ("ICLALL", 0x032C, 0xF3EF), ("USRCMD", 0x032E, 0xFED2), ("ILOAD", 0x0330, 0xF549),
    ("ISAVE", 0x0332, 0xF685),
]
VIA_VECTOR = {
    "OPEN": "IOPEN", "CLOSE": "ICLOSE", "CHKIN": "ICHKIN", "CHKOUT": "ICKOUT", "CLRCHN": "ICLRCN",
    "CHRIN": "IBASIN", "CHROUT": "IBSOUT", "STOP": "ISTOP", "GETIN": "IGETIN", "CLALL": "ICLALL",
}
# LOAD and SAVE jump directly to ROM code that then goes through ILOAD/ISAVE.
LOAD_SAVE = {"LOAD": (0xF542, "ILOAD"), "SAVE": (0xF675, "ISAVE")}
KEYLOG, KEYLOG_DEFAULT = 0x028F, 0xEBDC

ST, DFLTN, DFLTO, LDTND = 0x90, 0x99, 0x9A, 0x98
STKEY, MSGFLG, NDX = 0x91, 0x9D, 0xC6
FNLEN, LA, SA, FA, FNADR = 0xB7, 0xB8, 0xB9, 0xBA, 0xBB
TIME = 0xA0
PNTR, TBLX = 0xD3, 0xD6
LAT, FAT, SAT, KEYD = 0x0259, 0x0263, 0x026D, 0x0277
MEMSTR, MEMHIGH, TIMOUT, HIBASE, XMAX = 0x0281, 0x0283, 0x0285, 0x0288, 0x0289

COLS, ROWS = 22, 23
UNEXPANDED_DEFAULT = {"MEMTOP": 0x1E00, "MEMBOT": 0x1000, "HIBASE": 0x1E}
EXPANDED_DEFAULT = {"MEMTOP": 0x8000, "MEMBOT": 0x1200, "HIBASE": 0x10}

VIA1_PA = (0x9111, 0x911F)
VIA2_PB, VIA2_DDRB = 0x9120, 0x9122


class VectorClobbered(RuntimeError):
    pass


class Vic20Sim:
    def __init__(self, path, base=None, vectored=False, irq=0, unexpanded=True):
        self.mem = ObservableMemory()
        self.mpu = MPU(memory=self.mem)
        self.unexpanded = unexpanded
        self.lost_writes = []
        if base is None:
            base = 0x1001 if unexpanded else 0x1201
        data = open(path, "rb").read()
        if unexpanded and base + len(data) > 0x1E00:
            raise RuntimeError("program ends at $%04X, past the unexpanded VIC-20's $1E00 screen"
                               % (base + len(data)))
        for i, b in enumerate(data):
            self.mem[base + i] = b
        self.base = base
        self.vectored = vectored
        self.irq = irq
        self.out, self.lines, self.typed, self.calls = [], [], [], []
        self.pending_line = []
        self.disk = {}
        self.devices = {8}
        self.files = {}  # logical file number -> {"dev", "sa", "name", "write", "pos"}
        self.iec, self.iec_in = [], []
        self.vic, self.vic_log = {0x02: 0x96 if unexpanded else 0x16, 0x03: 0x2E, 0x0F: 0x1B}, []
        self.raster = self.raster_latch = 0
        self.lpx = self.lpy = 0
        self.potx = self.poty = 0
        self.joy = 0
        self.via1, self.via2 = {}, {0x02: 0xFF, 0x00: 0xF7}
        self.sei_log = []
        self.color_ram = {}
        self.irqs = 0
        defaults = UNEXPANDED_DEFAULT if unexpanded else EXPANDED_DEFAULT
        m = self.mem
        m[DFLTO] = 3
        m[XMAX] = 10
        m[HIBASE] = defaults["HIBASE"]
        self.put_word(MEMSTR, defaults["MEMBOT"])
        self.put_word(MEMHIGH, defaults["MEMTOP"])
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
        m.subscribe_to_read(range(0x9000, 0x9800), self.io_read)
        m.subscribe_to_write(range(0x9000, 0x9800), self.io_write)
        if unexpanded:
            for lo, hi in ((0x0400, 0x1000), (0x2000, 0x8000)):
                m.subscribe_to_read(range(lo, hi), self.open_bus_read)
                m.subscribe_to_write(range(lo, hi), self.open_bus_write)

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

    # --- unpopulated memory ---

    def open_bus_read(self, addr):
        return addr >> 8

    def open_bus_write(self, addr, value):
        self.lost_writes.append(addr)
        return None

    # --- memory-mapped chips ---

    def io_read(self, addr):
        if 0x9000 <= addr < 0x9100:
            reg = addr & 0x0F
            if reg == 0x03:
                return (self.vic.get(reg, 0) & 0x7F) | (0x80 if self.raster_latch & 1 else 0)
            if reg == 0x04:
                # Each read of $9004 moves the beam on a line; $9003 bit 7 reads bit 0 of the
                # line $9004 last returned.
                self.raster_latch = self.raster
                self.raster = (self.raster + 1) % 312
                return self.raster_latch >> 1
            if reg == 0x06:
                return self.lpx
            if reg == 0x07:
                return self.lpy
            if reg == 0x08:
                return self.potx
            if reg == 0x09:
                return self.poty
            return self.vic.get(reg, 0)
        if 0x9110 <= addr < 0x9120:
            if addr in VIA1_PA:
                # Joystick up/down/left/fire on bits 2-5, active low; the other lines float high.
                lines = 0xFF
                for bit, line in ((0x01, 0x04), (0x02, 0x08), (0x04, 0x10), (0x10, 0x20)):
                    if self.joy & bit:
                        lines &= ~line & 0xFF
                return lines
            return self.via1.get(addr & 0x0F, 0)
        if 0x9120 <= addr < 0x9130:
            reg = addr & 0x0F
            if reg == 0x00:
                ddr = self.via2.get(0x02, 0)
                self.sei_log.append((ddr, self.mpu.p & IFLAG != 0))
                inputs = 0x7F if self.joy & 0x08 else 0xFF
                return ((self.via2.get(0x00, 0) & ddr) | (inputs & ~ddr)) & 0xFF
            return self.via2.get(reg, 0)
        if 0x9400 <= addr < 0x9800:
            return self.color_ram.get(addr - 0x9400, 0) | 0xF0
        return 0

    def io_write(self, addr, value):
        if 0x9000 <= addr < 0x9100:
            self.vic[addr & 0x0F] = value
            self.vic_log.append((addr & 0x0F, value))
        elif 0x9110 <= addr < 0x9120:
            self.via1[addr & 0x0F] = value
        elif 0x9120 <= addr < 0x9130:
            self.via2[addr & 0x0F] = value
        elif 0x9400 <= addr < 0x9800:
            self.color_ram[addr - 0x9400] = value & 0x0F
        return None

    # --- console ---

    def chrout(self):
        c = self.mpu.a
        out = self.mem[DFLTO]
        if out != 3:
            lfn = self.chan_out
            if lfn is not None:
                f = self.files[lfn]
                self.disk.setdefault(f["name"], bytearray()).append(c)
            self.ok()
            return
        self.out.append(c)
        row, col = self.mem[TBLX], self.mem[PNTR]
        if c == 13:
            row, col = min(row + 1, ROWS - 1), 0
        elif c == 147 or c == 19:
            row, col = 0, 0
        elif 32 <= c < 128 or 160 <= c:
            col += 1
            if col == COLS:
                row, col = min(row + 1, ROWS - 1), 0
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
            self.mpu.a = self.read_byte(self.chan_in)
        self.ok()

    def getin(self):
        if self.mem[DFLTN] != 0:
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
        # Z set when STKEY holds $FE (RUN/STOP down); then CLRCHN and an empty keyboard buffer.
        if self.mem[STKEY] == 0xFE:
            self.clrchn()
            self.mem[NDX] = 0
            self.mpu.a = 0
            self.mpu.p |= ZERO
        else:
            self.mpu.a = self.mem[STKEY]
            self.mpu.p &= ~ZERO & 0xFF

    def screen(self):
        self.mpu.x, self.mpu.y = COLS, ROWS

    def plot(self):
        if not self.carry_in():
            self.mem[TBLX], self.mem[PNTR] = self.mpu.x, self.mpu.y
        self.mpu.x, self.mpu.y = self.mem[TBLX], self.mem[PNTR]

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
        self.bounds(MEMHIGH)

    def membot(self):
        self.bounds(MEMSTR)

    def iobase(self):
        self.mpu.x, self.mpu.y = 0x10, 0x91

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

    def chkin(self):
        la = self.mpu.x
        if self.lfn_slot(la) is None:
            return self.error(3)
        f = self.files[la]
        if f["dev"] == 3 or (f["dev"] >= 4 and f["write"]):
            return self.error(6)
        self.mem[DFLTN] = f["dev"]
        self.chan_in = la
        self.ok()

    def chkout(self):
        la = self.mpu.x
        if self.lfn_slot(la) is None:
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
        if data is None or f["pos"] >= len(data):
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
            if self.irq and i % self.irq == self.irq - 1 and not (mpu.p & IFLAG):
                self.interrupt()
            pc = mpu.pc
            if pc in self.models:
                fn = self.models[pc]
                self.calls.append(fn.__name__.upper())
                fn()
                self._rts()
                continue
            if pc >= 0xC000:
                if self.vectored and pc in KERNAL:
                    name = KERNAL[pc]
                    if name in VIA_VECTOR:
                        self.check_vector(VIA_VECTOR[name])
                else:
                    raise RuntimeError("jumped to unmodeled ROM address $%04X" % pc)
            mpu.step()
            if mpu.pc == pc:
                v = self.mem[2] | (self.mem[3] << 8)
                return v - 0x10000 if v >= 0x8000 else v
        raise RuntimeError("simulator never reached the halt loop")
