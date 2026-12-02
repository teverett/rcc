"""Runs a linked --target=6502 flat binary as an Atari 400/800 program on
py65's 6502 core, for tests/run_atari400_rt_tests.sh.

The Atari OS ROM isn't distributed with this project, so its two I/O entry
points are models written from the Atari 400/800 Operating System User's
Manual:

CIOV ($E456) reads the IOCB at $0340 + X, as the real CIO does: it checks X
is a multiple of 16 below $80, dispatches on ICCOM, moves data between the
devices below and ICBAL/ICBLL (or A, for a GET/PUT CHARACTERS with
ICBLL = 0), writes the byte count back to ICBLL/ICBLH and the status to ICSTA
and Y (N set on an error), and returns. A SPECIAL (XIO) on a closed IOCB
opens the device named at ICBAL just for that command.

  E:  output goes to `out`; GET reads `lines` one line at a time.
  K:  GET pops `keys`; a GET with none left raises.
  S:  a `pixels` dict per graphics mode; PUT/GET plot/read at COLCRS/ROWCRS,
      DRAWTO (17) and FILL (18) draw from OLDCOL/OLDROW in ATACHR/FILDAT.
  D:  an in-memory DOS 2 disk in `files` (read, write, append, update and
      directory opens; RENAME/DELETE/LOCK/UNLOCK/NOTE/POINT/FORMAT XIOs).
      The last byte of a file is returned with status 3, as DOS 2 does.
  C:  one cassette file in `tape`.

SIOV ($E459) reads the device control block at $0300 for disk drives 1-4
holding 720 128-byte sectors in `sectors`.

POKEY writes ($D200-$D20F) are logged in `pokey` (address, value); CONSOL
($D01F) reads `consol`. With `vbi` set, RTCLOK ($12-$14) advances every
`vbi` instructions, as the vertical blank interrupt does.
"""

from py65.devices.mpu6502 import MPU
from py65.memory import ObservableMemory

CIOV, SIOV = 0xE456, 0xE459
EOL = 155

ICHID, ICDNO, ICCOM, ICSTA, ICBAL, ICBLL, ICAX1, ICAX2, ICAX3, ICAX5 = 0, 1, 2, 3, 4, 8, 10, 11, 12, 14

COLCRS, ROWCRS, OLDROW, OLDCOL = 0x55, 0x54, 0x5A, 0x5B
SAVMSC, SDLSTL, ATACHR, FILDAT, CH = 0x58, 0x230, 0x2FB, 0x2FD, 0x2FC

# (columns, rows, rows with the text window, color mask) per graphics mode.
MODES = {
    0: (40, 24, 24, 0xFF), 1: (20, 24, 20, 0xFF), 2: (20, 12, 10, 0xFF),
    3: (40, 24, 20, 3), 4: (80, 48, 40, 1), 5: (80, 48, 40, 3),
    6: (160, 96, 80, 1), 7: (160, 96, 80, 3), 8: (320, 192, 160, 1),
    9: (80, 192, 192, 15), 10: (80, 192, 192, 15), 11: (80, 192, 192, 15),
}

SECTOR_DATA = 125


class Device:
    def __init__(self, sim):
        self.sim = sim

    def open(self, n, spec, aux1, aux2):
        return 1

    def close(self, n):
        return 1

    def get(self, n):
        return 0, 146

    def put(self, n, b):
        return 146

    def status(self, n):
        return 1

    def special(self, n, cmd, spec, aux1, aux2, temporary):
        return 146


class Editor(Device):
    def __init__(self, sim):
        super().__init__(sim)
        self.pending = []

    def get(self, n):
        if not self.pending:
            line = self.sim.lines.pop(0) if self.sim.lines else ""
            self.pending = [ord(c) for c in line] + [EOL]
        return self.pending.pop(0), 1

    def put(self, n, b):
        self.sim.out.append(b)
        return 1


class Keyboard(Device):
    def get(self, n):
        if not self.sim.keys:
            raise RuntimeError("K: GET with no key left - a real Atari would wait forever")
        self.sim.mem[CH] = 0xFF
        return self.sim.keys.pop(0), 1


class Screen(Device):
    def open(self, n, spec, aux1, aux2):
        sim = self.sim
        mode = aux2 & 15
        if mode not in MODES:
            return 145
        cols, rows, split_rows, mask = MODES[mode]
        sim.mode = mode
        sim.split = bool(aux1 & 16) and mode < 9
        sim.cleared = not (aux1 & 32)
        if sim.cleared:
            sim.pixels = {}
        sim.setw(SAVMSC, 0x7000 + mode * 0x100)
        sim.setw(SDLSTL, 0x6C00 + mode * 0x10)
        sim.mem[ROWCRS] = 0
        sim.setw(COLCRS, 0)
        return 1

    def bounds(self):
        cols, rows, split_rows, mask = MODES[self.sim.mode]
        return cols, (split_rows if self.sim.split else rows), mask

    def cursor(self):
        sim = self.sim
        x, y = sim.word(COLCRS), sim.mem[ROWCRS]
        cols, rows, mask = self.bounds()
        return (x, y) if x < cols and y < rows else None

    def advance(self, x, y):
        sim = self.sim
        sim.mem[OLDROW] = y
        sim.setw(OLDCOL, x)
        cols, rows, mask = self.bounds()
        x += 1
        if x >= cols:
            x, y = 0, y + 1
        sim.setw(COLCRS, x)
        sim.mem[ROWCRS] = y & 0xFF

    def put(self, n, b):
        pos = self.cursor()
        if pos is None:
            return 141
        self.sim.pixels[pos] = b & self.bounds()[2]
        self.advance(*pos)
        return 1

    def get(self, n):
        pos = self.cursor()
        if pos is None:
            return 0, 141
        v = self.sim.pixels.get(pos, 0)
        self.advance(*pos)
        return v, 1

    def special(self, n, cmd, spec, aux1, aux2, temporary):
        sim = self.sim
        if cmd not in (17, 18):
            return 146
        end = self.cursor()
        if end is None:
            return 141
        start = (sim.word(OLDCOL), sim.mem[OLDROW])
        color = sim.mem[ATACHR] & self.bounds()[2]
        points = line(start, end)
        sim.drawn.append((cmd, start, end, color))
        cols = self.bounds()[0]
        for (x, y) in points:
            sim.pixels[(x, y)] = color
            if cmd == 18:
                fx = x + 1
                while fx < cols and sim.pixels.get((fx, y), 0) == 0:
                    sim.pixels[(fx, y)] = sim.mem[FILDAT] & self.bounds()[2]
                    fx += 1
        sim.mem[OLDROW] = end[1]
        sim.setw(OLDCOL, end[0])
        return 1


def line(a, b):
    (x0, y0), (x1, y1) = a, b
    dx, dy = abs(x1 - x0), -abs(y1 - y0)
    sx, sy = (1 if x0 < x1 else -1), (1 if y0 < y1 else -1)
    err = dx + dy
    pts = []
    while True:
        pts.append((x0, y0))
        if (x0, y0) == (x1, y1):
            return pts
        e2 = 2 * err
        if e2 >= dy:
            err += dy
            x0 += sx
        if e2 <= dx:
            err += dx
            y0 += sy


def valid_name(name):
    base, _, ext = name.partition(".")
    return (1 <= len(base) <= 8 and len(ext) <= 3 and base[0].isalpha()
            and (base + ext).isalnum() and name.count(".") <= 1)


class Disk(Device):
    """DOS 2: files[name] = {"data": bytearray, "locked": bool, "first": sector}."""

    def __init__(self, sim):
        super().__init__(sim)
        self.handles = {}
        self.next_sector = 4

    def parse(self, spec):
        dev, _, name = spec.partition(":")
        unit = int(dev[1:]) if len(dev) > 1 else 1
        if unit < 1 or unit > 4:
            return None, 160
        return name.upper(), 1

    def open(self, n, spec, aux1, aux2):
        files = self.sim.files
        name, st = self.parse(spec)
        if name is None:
            return st
        if aux1 == 6:
            self.handles[n] = {"name": None, "pos": 0, "mode": 6, "data": self.directory(name)}
            return 1
        if not valid_name(name):
            return 165
        if aux1 == 8:
            if name in files and files[name]["locked"]:
                return 167
            first = files[name]["first"] if name in files else self.allocate()
            files[name] = {"data": bytearray(), "locked": False, "first": first}
            self.handles[n] = {"name": name, "pos": 0, "mode": 8}
        elif aux1 in (4, 9, 12):
            if name not in files:
                return 170
            if aux1 != 4 and files[name]["locked"]:
                return 167
            pos = len(files[name]["data"]) if aux1 == 9 else 0
            self.handles[n] = {"name": name, "pos": pos, "mode": aux1}
        else:
            return 168
        return 1

    def allocate(self):
        s = self.next_sector
        self.next_sector += 40
        return s

    def directory(self, pattern):
        rows = []
        for name in sorted(self.sim.files):
            f = self.sim.files[name]
            base, _, ext = name.partition(".")
            sectors = max(1, (len(f["data"]) + SECTOR_DATA - 1) // SECTOR_DATA)
            rows.append(("*" if f["locked"] else " ") + " " + base.ljust(8) + ext.ljust(3) + " %03d" % sectors)
        rows.append("%03d FREE SECTORS" % 707)
        return bytearray(b"".join(r.encode() + bytes([EOL]) for r in rows))

    def data(self, h):
        return h["data"] if h["mode"] == 6 else self.sim.files[h["name"]]["data"]

    def close(self, n):
        self.handles.pop(n, None)
        return 1

    def get(self, n):
        h = self.handles[n]
        data = self.data(h)
        if h["pos"] >= len(data):
            return 0, 136
        b = data[h["pos"]]
        h["pos"] += 1
        return b, (3 if h["pos"] == len(data) else 1)

    def put(self, n, b):
        h = self.handles[n]
        data = self.data(h)
        if h["mode"] == 12 and h["pos"] >= len(data):
            return 136
        if h["pos"] < len(data):
            data[h["pos"]] = b
        else:
            data.append(b)
        h["pos"] += 1
        return 1

    def special(self, n, cmd, spec, aux1, aux2, temporary):
        sim, files = self.sim, self.sim.files
        if cmd in (37, 38):
            if temporary:
                return 133
            h = self.handles[n]
            if h["mode"] == 6:
                return 168
            f = files[h["name"]]
            base = sim.iocb(n)
            if cmd == 38:
                sim.setw(base + ICAX3, f["first"] + h["pos"] // SECTOR_DATA)
                sim.mem[base + ICAX5] = h["pos"] % SECTOR_DATA
                return 1
            sector, byte = sim.word(base + ICAX3), sim.mem[base + ICAX5]
            pos = (sector - f["first"]) * SECTOR_DATA + byte
            if sector < f["first"] or byte >= SECTOR_DATA or pos > len(f["data"]):
                return 166
            h["pos"] = pos
            return 1
        if cmd == 254:
            name, st = self.parse(spec)
            if name is None:
                return st
            files.clear()
            return 1
        if cmd not in (32, 33, 35, 36):
            return 168
        name, st = self.parse(spec)
        if name is None:
            return st
        if cmd == 32:
            old, _, new = name.partition(",")
            if not valid_name(old) or not valid_name(new):
                return 165
            if old not in files:
                return 170
            if files[old]["locked"]:
                return 167
            files[new] = files.pop(old)
            return 1
        if not valid_name(name):
            return 165
        if name not in files:
            return 170
        if cmd == 33:
            if files[name]["locked"]:
                return 167
            del files[name]
        else:
            files[name]["locked"] = cmd == 35
        return 1


class Cassette(Device):
    def __init__(self, sim):
        super().__init__(sim)
        self.pos = 0

    def open(self, n, spec, aux1, aux2):
        if aux1 == 8:
            self.sim.tape = bytearray()
        elif aux1 != 4:
            return 168
        self.pos = 0
        return 1

    def get(self, n):
        if self.pos >= len(self.sim.tape):
            return 0, 136
        self.pos += 1
        return self.sim.tape[self.pos - 1], 1

    def put(self, n, b):
        self.sim.tape.append(b)
        return 1


class Atari400Sim:
    def __init__(self, path, base=0x2000, vbi=0):
        self.mem = ObservableMemory()
        self.mpu = MPU(memory=self.mem)
        data = open(path, "rb").read()
        for i, b in enumerate(data):
            self.mem[base + i] = b
        self.base = base
        self.vbi = vbi
        self.out = []
        self.lines = []
        self.keys = []
        self.files = {}
        self.tape = bytearray()
        self.pixels = {}
        self.drawn = []
        self.mode = 0
        self.split = False
        self.cleared = False
        self.pokey = []
        self.consol = 7
        self.cio_calls = []
        self.sio_calls = []
        self.sectors = {}
        self.drives = {1}
        self.devices = {"E": Editor(self), "K": Keyboard(self), "S": Screen(self),
                        "D": Disk(self), "C": Cassette(self)}
        self.handler_ids = {k: i * 16 for i, k in enumerate(self.devices)}
        self.open = {}
        m = self.mem
        for n in range(8):
            m[self.iocb(n) + ICHID] = 0xFF
        self.open[0] = ("E", 4 | 8)
        m[self.iocb(0) + ICHID] = self.handler_ids["E"]
        m[self.iocb(0) + ICAX1] = 12
        m[CH] = 0xFF
        for i in range(4):
            m[0x278 + i] = 15
            m[0x284 + i] = 1
        for i in range(8):
            m[0x270 + i] = 228
            m[0x27C + i] = 1
        self.mem.subscribe_to_write(range(0xD200, 0xD210), self._pokey_write)
        self.mem.subscribe_to_read([0xD01F], lambda addr: self.consol)

    def _pokey_write(self, addr, value):
        self.pokey.append((addr, value))
        return None

    def iocb(self, n):
        return 0x340 + 16 * n

    def word(self, addr):
        return self.mem[addr] | (self.mem[addr + 1] << 8)

    def setw(self, addr, v):
        self.mem[addr] = v & 0xFF
        self.mem[addr + 1] = (v >> 8) & 0xFF

    def text(self):
        return "".join("\n" if b == EOL else chr(b) for b in self.out)

    def spec_at(self, addr):
        s = ""
        for i in range(64):
            b = self.mem[addr + i]
            if b == EOL:
                return s
            s += chr(b)
        return None

    def find_device(self, spec):
        if spec is None or ":" not in spec[:3]:
            return None
        dev = spec[0].upper()
        return dev if dev in self.devices else None

    # --- CIO -------------------------------------------------------------

    def cio(self):
        mpu = self.mpu
        x = mpu.x
        if x & 0x0F or x >= 0x80:
            self.cio_calls.append((x, None))
            self._cio_return(134)
            return
        n = x >> 4
        b = self.iocb(n)
        cmd = self.mem[b + ICCOM]
        self.cio_calls.append((n, cmd))
        st = self._cio_dispatch(n, b, cmd)
        self.mem[b + ICSTA] = st
        self._cio_return(st)

    def _cio_return(self, st):
        mpu = self.mpu
        mpu.y = st
        if st >= 128:
            mpu.p |= 0x80
        else:
            mpu.p &= ~0x80

    def _cio_dispatch(self, n, b, cmd):
        m = self.mem
        if cmd == 3:
            if n in self.open:
                return 129
            spec = self.spec_at(self.word(b + ICBAL))
            dev = self.find_device(spec)
            if dev is None:
                return 130
            aux1, aux2 = m[b + ICAX1], m[b + ICAX2]
            st = self.devices[dev].open(n, spec, aux1, aux2)
            if st < 128:
                self.open[n] = (dev, aux1)
                m[b + ICHID] = self.handler_ids[dev]
                m[b + ICDNO] = int(spec[1]) if spec[1].isdigit() else 1
            return st
        if cmd == 12:
            if n not in self.open:
                return 1
            dev, _ = self.open.pop(n)
            m[b + ICHID] = 0xFF
            return self.devices[dev].close(n)
        if cmd >= 14:
            if n in self.open:
                dev = self.open[n][0]
                return self.devices[dev].special(n, cmd, None, m[b + ICAX1], m[b + ICAX2], False)
            spec = self.spec_at(self.word(b + ICBAL))
            dev = self.find_device(spec)
            if dev is None:
                return 130
            return self.devices[dev].special(n, cmd, spec, m[b + ICAX1], m[b + ICAX2], True)
        if n not in self.open:
            return 133
        dev, aux1 = self.open[n]
        handler = self.devices[dev]
        if cmd == 13:
            return handler.status(n)
        if cmd in (4, 5, 6, 7):
            if not aux1 & 4:
                return 131
            return self._get(n, b, handler, cmd in (4, 5))
        if cmd in (8, 9, 10, 11):
            if not aux1 & 8:
                return 135
            return self._put(n, b, handler, cmd in (8, 9))
        return 132

    def _get(self, n, b, handler, record):
        length = self.word(b + ICBLL)
        if not record and length == 0:
            v, st = handler.get(n)
            self.mpu.a = v
            return st
        buf = self.word(b + ICBAL)
        count, st = 0, 1
        while count < length:
            v, st = handler.get(n)
            if st >= 128:
                break
            self.mem[(buf + count) & 0xFFFF] = v
            count += 1
            if record and v == EOL:
                break
        else:
            if record and (count == 0 or self.mem[(buf + count - 1) & 0xFFFF] != EOL):
                while True:
                    v, st2 = handler.get(n)
                    if st2 >= 128 or v == EOL:
                        break
                st = 137
        self.setw(b + ICBLL, count)
        return st

    def _put(self, n, b, handler, record):
        length = self.word(b + ICBLL)
        if not record and length == 0:
            return handler.put(n, self.mpu.a)
        buf = self.word(b + ICBAL)
        count, st = 0, 1
        while count < length:
            v = self.mem[(buf + count) & 0xFFFF]
            st = handler.put(n, v)
            if st >= 128:
                break
            count += 1
            if record and v == EOL:
                break
        else:
            if record:
                st = handler.put(n, EOL)
        self.setw(b + ICBLL, count)
        return st

    # --- SIO -------------------------------------------------------------

    def sio(self):
        m = self.mem
        dev, unit, cmd, dstats = m[0x300], m[0x301], m[0x302], m[0x303]
        buf, length, aux = self.word(0x304), self.word(0x308), self.word(0x30A)
        self.sio_calls.append((dev, unit, cmd, dstats, buf, length, aux))
        st = 1
        if dev != 0x31 or unit not in self.drives:
            st = 138
        elif cmd == 0x52:
            if dstats != 0x40 or length != 128 or not 1 <= aux <= 720:
                st = 144
            else:
                data = self.sectors.get((unit, aux), bytes((aux + i) & 0xFF for i in range(128)))
                for i in range(128):
                    m[(buf + i) & 0xFFFF] = data[i]
        elif cmd in (0x50, 0x57):
            if dstats != 0x80 or length != 128 or not 1 <= aux <= 720:
                st = 144
            else:
                self.sectors[(unit, aux)] = bytes(m[(buf + i) & 0xFFFF] for i in range(128))
        elif cmd == 0x53:
            if dstats != 0x40 or length != 4:
                st = 144
            else:
                for i, v in enumerate((0x10, 0xFF, 0xE0, 0x00)):
                    m[(buf + i) & 0xFFFF] = v
        else:
            st = 139
        m[0x303] = st
        self._cio_return(st)

    # --- running ---------------------------------------------------------

    def _rts(self):
        mpu = self.mpu
        sp = mpu.sp
        lo = self.mem[0x100 + ((sp + 1) & 0xFF)]
        hi = self.mem[0x100 + ((sp + 2) & 0xFF)]
        mpu.sp = (sp + 2) & 0xFF
        mpu.pc = (((hi << 8) | lo) + 1) & 0xFFFF

    def _tick(self):
        clock = (self.mem[0x12] << 16 | self.mem[0x13] << 8 | self.mem[0x14]) + 1
        self.mem[0x12], self.mem[0x13], self.mem[0x14] = (clock >> 16) & 0xFF, (clock >> 8) & 0xFF, clock & 0xFF

    def run(self, steps=3_000_000):
        mpu = self.mpu
        mpu.pc = self.base
        for i in range(steps):
            if self.vbi and i % self.vbi == self.vbi - 1:
                self._tick()
            pc = mpu.pc
            if pc == CIOV:
                self.cio()
                self._rts()
                continue
            if pc == SIOV:
                self.sio()
                self._rts()
                continue
            if pc >= 0xC000:
                raise RuntimeError("jumped to unmodeled OS address $%04X" % pc)
            mpu.step()
            if mpu.pc == pc:
                v = self.mem[2] | (self.mem[3] << 8)
                return v - 0x10000 if v >= 0x8000 else v
        raise RuntimeError("simulator never reached the halt loop")
