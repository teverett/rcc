"""Runs a linked --target=6502 flat binary as an Apple ][ program on py65's
6502 core, for tests/run_apple2_rt_tests.sh.

The Monitor/Applesoft ROM isn't distributed with this project, so ROM entry
points are traps: when the program counter reaches a trapped address the
handler runs in Python with the CPU registers as the ROM routine would see
them, then the simulator returns as the routine's RTS would. Every trap is
logged as (address, A, X, Y) in `calls`, and the Monitor's A1/A2/A4
pointers ($3C/$3E/$42) at that moment in `monitor_args`. A handful of traps also model what
the real routine does to memory (COUT/CROUT print into `out`, TABV stores
CV, GETLN fills $200 from `lines` and echoes it, KEYIN stores A at (BASL),Y and MOVE
copies through (A1),Y the way the ROM does), so a wrapper that sets up the wrong registers gets the wrong
result instead of just a different log entry.

Passing `rom=<path>` instead loads a 12K $D000-$FFFF ROM image and runs the
real ROM code, with no traps except the MLI.

$C000-$C07F is modeled as the soft switches: KBD/KBDSTRB read from `keys`,
SPKR counts `clicks`, $C050-$C05F reads are logged in `switches`, and the
push buttons read `buttons`.

$BF00 is a model of the ProDOS 8 MLI (ProDOS 8 Technical Reference Manual,
ch. 4) over an in-memory volume /TEST: it reads the command byte and
parameter-list address after the JSR, validates the parameter count, acts
on the parameter list, and returns to the JSR + 3 with A = the error code
and carry set on error, as the real MLI does.
"""

from py65.devices.mpu6502 import MPU
from py65.memory import ObservableMemory

COUT, COUT1, CROUT, CROUT1 = 0xFDED, 0xFDF0, 0xFD8E, 0xFD8B
GETLN, GETLNZ, GETLN1 = 0xFD6A, 0xFD67, 0xFD6F
RDKEY, RDCHAR, KEYIN = 0xFD0C, 0xFD35, 0xFD1B
TABV, MOVE, VFY = 0xFB5B, 0xFE2C, 0xFE36

# Every ROM routine apple2.c calls, so a stray JSR to an untrapped address
# fails loudly instead of running into zeroed memory.
ROM_ENTRIES = {
    0xFDED: "COUT", 0xFDF0: "COUT1", 0xFD8E: "CROUT", 0xFD8B: "CROUT1",
    0xFDDA: "PRBYTE", 0xFDE3: "PRHEX", 0xF941: "PRNTAX", 0xF948: "PRBLNK",
    0xF94A: "PRBL2", 0xFF2D: "PRERR", 0xFF3A: "BELL", 0xFD0C: "RDKEY",
    0xFD35: "RDCHAR", 0xFD1B: "KEYIN", 0xFD6A: "GETLN", 0xFD67: "GETLNZ",
    0xFD6F: "GETLN1", 0xFC58: "HOME", 0xFB2F: "INIT", 0xFB5B: "TABV",
    0xFC9C: "CLREOL", 0xFC42: "CLREOP", 0xFC70: "SCROLL", 0xFE80: "SETINV",
    0xFE84: "SETNORM", 0xFB39: "SETTXT", 0xFB40: "SETGR", 0xFE89: "SETKBD",
    0xFE8B: "INPORT", 0xFE93: "SETVID", 0xFE95: "OUTPORT", 0xFE2C: "MOVE",
    0xFE36: "VFY", 0xFECD: "WRITE", 0xFEFD: "READ", 0xFF69: "MONZ",
    0xFB1E: "PREAD", 0xFCA8: "WAIT", 0xF832: "CLRSCR", 0xF836: "CLRTOP",
    0xF864: "SETCOL", 0xF85F: "NEXTCOL", 0xF800: "PLOT", 0xF819: "HLINE",
    0xF828: "VLINE", 0xF871: "SCRN", 0xF3E2: "HGR", 0xF3D8: "HGR2",
    0xF3F2: "HCLR", 0xF3F6: "BKGND", 0xF411: "HPOSN", 0xF457: "HPLOT0",
    0xF53A: "HGLIN", 0xF601: "DRAW0", 0xF65D: "XDRAW0",
}

MLI = 0xBF00


class Apple2Sim:
    def __init__(self, path, base=0x0800, rom=None):
        self.mem = ObservableMemory()
        self.mpu = MPU(memory=self.mem)
        data = open(path, "rb").read()
        for i, b in enumerate(data):
            self.mem[base + i] = b
        self.base = base
        self.calls = []
        self.monitor_args = []
        self.out = []
        self.lines = []
        self.keys = []
        self.buttons = [0, 0, 0]
        self.paddles = [0, 0, 0, 0]
        self.switches = []
        self.clicks = 0
        self.quit = False
        self.prodos = ProDOS(self)
        self.traps = {}
        self.rom_mode = rom is not None
        if rom is not None:
            image = open(rom, "rb").read()
            for i, b in enumerate(image):
                self.mem._subject[0xD000 + i] = b
            self._init_monitor_state()
        else:
            for addr in ROM_ENTRIES:
                self.traps[addr] = self._log_only
            self.traps.update({
                COUT: self._cout, COUT1: self._cout, CROUT: self._crout,
                CROUT1: self._crout, GETLN: self._getln, GETLNZ: self._getln,
                GETLN1: self._getln, RDKEY: self._rdkey, RDCHAR: self._rdkey,
                KEYIN: self._keyin, TABV: self._tabv, MOVE: self._move,
                0xFB1E: self._pread,
            })
        self.mem.subscribe_to_read(range(0xC000, 0xC080), self._io_read)
        self.mem.subscribe_to_write(range(0xC000, 0xC080), self._io_write)

    def _init_monitor_state(self):
        m = self.mem._subject
        m[0x20], m[0x21], m[0x22], m[0x23] = 0, 40, 0, 24
        m[0x24], m[0x25], m[0x28], m[0x29] = 0, 0, 0x00, 0x04
        m[0x32], m[0x33] = 0xFF, 0xBF
        m[0x36], m[0x37], m[0x38], m[0x39] = 0xF0, 0xFD, 0x1B, 0xFD
        for a in range(0x400, 0x800):
            m[a] = 0xA0

    # --- soft switches -------------------------------------------------------

    def _io_read(self, addr):
        if addr == 0xC000:
            return (self.keys[0] | 0x80) if self.keys else 0x00
        if addr == 0xC010:
            if self.keys:
                self.keys.pop(0)
            return 0x00
        if addr == 0xC030:
            self.clicks += 1
            return 0x00
        if 0xC050 <= addr <= 0xC05F:
            self.switches.append(addr)
            return 0x00
        if 0xC061 <= addr <= 0xC063:
            return 0x80 if self.buttons[addr - 0xC061] else 0x00
        return 0x00

    def _io_write(self, addr, value):
        if addr == 0xC010 and self.keys:
            self.keys.pop(0)
        return None

    # --- ROM traps -------------------------------------------------------------

    def _log_only(self):
        pass

    def _cout(self):
        self.out.append(chr(self.mpu.a & 0x7F))
        self.mem[0x24] = (self.mem[0x24] + 1) % 40

    def _crout(self):
        self.out.append("\n")
        self.mem[0x24] = 0

    def _tabv(self):
        self.mem[0x25] = self.mpu.a

    def _rdkey(self):
        self.mpu.a = (self.keys.pop(0) if self.keys else 0x0D) | 0x80

    def _keyin(self):
        # The ROM's KEYIN stores A back at (BASL),Y once a key arrives.
        self.mem[(self.word(0x28) + self.mpu.y) & 0xFFFF] = self.mpu.a
        self._rdkey()

    def _pread(self):
        self.mpu.y = self.paddles[self.mpu.x & 3]

    def _getln(self):
        line = self.lines.pop(0) if self.lines else ""
        for i, ch in enumerate(line):
            self.mem[0x200 + i] = ord(ch) | 0x80
        self.mem[0x200 + len(line)] = 0x8D
        self.mpu.x = len(line)
        self.out.append(line + "\n")
        self.mem[0x24] = 0

    def _move(self):
        # The ROM's MOVE: lda (A1L),y / sta (A4L),y / jsr NXTA4 / bcc MOVE.
        y = self.mpu.y
        a1 = self.word(0x3C)
        a2 = self.word(0x3E)
        a4 = self.word(0x42)
        while True:
            self.mem[(a4 + y) & 0xFFFF] = self.mem[(a1 + y) & 0xFFFF]
            done = a1 >= a2
            a1 = (a1 + 1) & 0xFFFF
            a4 = (a4 + 1) & 0xFFFF
            if done:
                break
        self.mem[0x3C], self.mem[0x3D] = a1 & 0xFF, a1 >> 8
        self.mem[0x42], self.mem[0x43] = a4 & 0xFF, a4 >> 8

    # --- running -----------------------------------------------------------------

    def word(self, addr):
        return self.mem[addr] | (self.mem[addr + 1] << 8)

    def _rts(self, extra=0):
        sp = self.mpu.sp
        lo = self.mem[0x100 + ((sp + 1) & 0xFF)]
        hi = self.mem[0x100 + ((sp + 2) & 0xFF)]
        self.mpu.sp = (sp + 2) & 0xFF
        self.mpu.pc = (((hi << 8) | lo) + 1 + extra) & 0xFFFF

    def _return_address(self):
        sp = self.mpu.sp
        lo = self.mem[0x100 + ((sp + 1) & 0xFF)]
        hi = self.mem[0x100 + ((sp + 2) & 0xFF)]
        return (((hi << 8) | lo) + 1) & 0xFFFF

    def run(self, steps=3_000_000):
        mpu = self.mpu
        mpu.pc = self.base
        for _ in range(steps):
            pc = mpu.pc
            if pc == MLI:
                self.prodos.call()
                if self.quit:
                    return None
                continue
            handler = self.traps.get(pc)
            if handler is not None:
                self.calls.append((pc, mpu.a, mpu.x, mpu.y))
                self.monitor_args.append((pc, self.word(0x3C), self.word(0x3E), self.word(0x42)))
                handler()
                self._rts()
                continue
            if pc >= 0xD000 and not self.rom_mode:
                raise RuntimeError("jumped to untrapped ROM address $%04X" % pc)
            mpu.step()
            if mpu.pc == pc:
                v = self.mem[2] | (self.mem[3] << 8)
                return v - 0x10000 if v >= 0x8000 else v
        raise RuntimeError("simulator never reached the halt loop")

    def addr_of(self, name):
        return [a for a, n in ROM_ENTRIES.items() if n == name][0]

    def entries(self, name):
        addr = self.addr_of(name)
        return [(a, x, y) for (pc, a, x, y) in self.calls if pc == addr]

    def a1_a2_a4(self, name):
        addr = self.addr_of(name)
        return [(a1, a2, a4) for (pc, a1, a2, a4) in self.monitor_args if pc == addr]

    def names(self):
        return [ROM_ENTRIES[pc] for (pc, a, x, y) in self.calls]

    def text(self):
        return "".join(self.out)


# --- ProDOS 8 MLI model ------------------------------------------------------------

E_BADCALL, E_PCOUNT, E_INTFULL, E_NODEV = 0x01, 0x04, 0x25, 0x28
E_BADPATH, E_BADREF, E_NODIR, E_NOVOL = 0x40, 0x43, 0x44, 0x45
E_NOFILE, E_DUP, E_EOF, E_RANGE, E_ACCESS, E_OPEN = 0x46, 0x47, 0x4C, 0x4D, 0x4E, 0x50
E_BADPARAM, E_BADBUF = 0x53, 0x56

PCOUNTS = {
    0x40: 2, 0x41: 1, 0x65: 4, 0x80: 3, 0x81: 3, 0x82: 0,
    0xC0: 7, 0xC1: 1, 0xC2: 2, 0xC3: 7, 0xC4: 10, 0xC5: 2, 0xC6: 1, 0xC7: 1,
    0xC8: 3, 0xC9: 3, 0xCA: 4, 0xCB: 4, 0xCC: 1, 0xCD: 1, 0xCE: 2, 0xCF: 2,
    0xD0: 2, 0xD1: 2, 0xD2: 2, 0xD3: 2,
}

VOLUME = "TEST"
UNIT = 0x60  # slot 6, drive 1


class ProDOS:
    def __init__(self, sim):
        self.sim = sim
        self.files = {}
        self.refs = {}
        self.prefix = "/" + VOLUME + "/"
        self.calls = []
        self.blocks = {}
        self.handlers = {}
        self.clock = (0, 0)
        self.reject_quit = None
        g = sim.mem._subject
        g[0xBF30] = UNIT
        g[0xBF94] = 0
        g[0xBF98] = 0xB3   # IIe, 128K, 80-column card, clock
        g[0xBFFF] = 0x23

    def m(self, addr):
        return self.sim.mem[addr & 0xFFFF]

    def setm(self, addr, v):
        self.sim.mem[addr & 0xFFFF] = v & 0xFF

    def w(self, addr):
        return self.m(addr) | (self.m(addr + 1) << 8)

    def setw(self, addr, v):
        self.setm(addr, v)
        self.setm(addr + 1, v >> 8)

    def path(self, addr):
        n = self.m(addr)
        if n == 0 or n > 64:
            return None
        text = "".join(chr(self.m(addr + 1 + i) & 0x7F) for i in range(n)).upper()
        full = text if text.startswith("/") else self.prefix + text
        return full.rstrip("/")

    def parent_ok(self, full):
        parent = full.rsplit("/", 1)[0]
        if parent == "/" + VOLUME:
            return True
        return parent in self.files and self.files[parent]["storage"] == 0x0D

    def call(self):
        sim = self.sim
        ret = sim._return_address()
        jsr_site = ret - 3
        cmd = self.m(jsr_site + 3)
        plist = self.w(jsr_site + 4)
        self.calls.append((cmd, plist))
        if cmd not in PCOUNTS:
            err = E_BADCALL
        elif self.m(plist) != PCOUNTS[cmd]:
            err = E_PCOUNT
        else:
            err = getattr(self, "c%02X" % cmd)(plist)
        if sim.quit:
            return
        sim.mpu.a = err
        if err:
            sim.mpu.p |= 0x01
        else:
            sim.mpu.p &= ~0x01
        sim._rts(extra=3)

    def info(self, full):
        if full == "/" + VOLUME:
            return {"access": 0xC3, "type": 0x0F, "aux": 280, "storage": 0x0F,
                    "data": bytearray(), "mdate": 0, "mtime": 0, "cdate": 0, "ctime": 0}
        return self.files.get(full)

    def is_open(self, full):
        return any(r["path"] == full for r in self.refs.values())

    def ref(self, plist):
        return self.refs.get(self.m(plist + 1))

    # Housekeeping calls.

    def cC0(self, p):  # CREATE
        full = self.path(self.w(p + 1))
        if full is None:
            return E_BADPATH
        if full in self.files or full == "/" + VOLUME:
            return E_DUP
        if not self.parent_ok(full):
            return E_NODIR
        storage = self.m(p + 7)
        if storage not in (0x01, 0x0D):
            return 0x4B
        cdate, ctime = self.w(p + 8), self.w(p + 10)
        if cdate == 0 and ctime == 0:
            cdate, ctime = self.clock
        self.files[full] = {"access": self.m(p + 3), "type": self.m(p + 4), "aux": self.w(p + 5),
                            "storage": storage, "data": bytearray(), "mdate": cdate,
                            "mtime": ctime, "cdate": cdate, "ctime": ctime}
        return 0

    def cC1(self, p):  # DESTROY
        full = self.path(self.w(p + 1))
        if full is None:
            return E_BADPATH
        if full not in self.files:
            return E_NOFILE
        if self.is_open(full):
            return E_OPEN
        if not self.files[full]["access"] & 0x80:
            return E_ACCESS
        del self.files[full]
        return 0

    def cC2(self, p):  # RENAME
        old, new = self.path(self.w(p + 1)), self.path(self.w(p + 3))
        if old is None or new is None or old.rsplit("/", 1)[0] != new.rsplit("/", 1)[0]:
            return E_BADPATH
        if old not in self.files:
            return E_NOFILE
        if new in self.files:
            return E_DUP
        if not self.files[old]["access"] & 0x40:
            return E_ACCESS
        self.files[new] = self.files.pop(old)
        for r in self.refs.values():
            if r["path"] == old:
                r["path"] = new
        return 0

    def cC3(self, p):  # SET_FILE_INFO
        full = self.path(self.w(p + 1))
        if full is None:
            return E_BADPATH
        f = self.files.get(full)
        if f is None:
            return E_NOFILE
        f["access"], f["type"], f["aux"] = self.m(p + 3), self.m(p + 4), self.w(p + 5)
        mdate, mtime = self.w(p + 10), self.w(p + 12)
        if mdate == 0 and mtime == 0:
            mdate, mtime = self.clock
        f["mdate"], f["mtime"] = mdate, mtime
        return 0

    def cC4(self, p):  # GET_FILE_INFO
        full = self.path(self.w(p + 1))
        if full is None:
            return E_BADPATH
        f = self.info(full)
        if f is None:
            return E_NOFILE
        self.setm(p + 3, f["access"])
        self.setm(p + 4, f["type"])
        size = len(f["data"])
        blocks = 1 if size <= 512 else (size + 511) // 512 + 1
        if f["storage"] == 0x0F:
            blocks = 7
        self.setw(p + 5, f["aux"])
        self.setm(p + 7, f["storage"])
        self.setw(p + 8, blocks)
        self.setw(p + 10, f["mdate"])
        self.setw(p + 12, f["mtime"])
        self.setw(p + 14, f["cdate"])
        self.setw(p + 16, f["ctime"])
        return 0

    def cC5(self, p):  # ON_LINE
        unit, buf = self.m(p + 1), self.w(p + 2)
        if unit not in (0, UNIT):
            return E_NODEV
        self.setm(buf, UNIT | len(VOLUME))
        for i, ch in enumerate(VOLUME):
            self.setm(buf + 1 + i, ord(ch))
        if unit == 0:
            self.setm(buf + 16, 0)
        return 0

    def cC6(self, p):  # SET_PREFIX
        addr = self.w(p + 1)
        n = self.m(addr)
        if n == 0:
            self.prefix = ""
            return 0
        full = self.path(addr)
        if full is None:
            return E_BADPATH
        f = self.info(full)
        if f is None:
            return E_NOFILE
        if f["storage"] not in (0x0D, 0x0F):
            return 0x4A
        self.prefix = full + "/"
        return 0

    def cC7(self, p):  # GET_PREFIX
        buf = self.w(p + 1)
        self.setm(buf, len(self.prefix))
        for i, ch in enumerate(self.prefix):
            self.setm(buf + 1 + i, ord(ch))
        return 0

    # Filing calls.

    def cC8(self, p):  # OPEN
        full = self.path(self.w(p + 1))
        if full is None:
            return E_BADPATH
        if full not in self.files:
            return E_NOFILE
        buf = self.w(p + 3)
        if buf & 0xFF:
            return E_BADBUF
        if self.is_open(full) and self.files[full]["access"] & 0x02:
            return E_OPEN
        n = 1
        while n in self.refs:
            n += 1
        if n > 8:
            return 0x42
        self.refs[n] = {"path": full, "mark": 0, "buf": buf, "mask": 0, "nl": 0,
                        "level": self.m(0xBF94)}
        self.setm(p + 5, n)
        return 0

    def cC9(self, p):  # NEWLINE
        r = self.ref(p)
        if r is None:
            return E_BADREF
        r["mask"], r["nl"] = self.m(p + 2), self.m(p + 3)
        return 0

    def cCA(self, p):  # READ
        r = self.ref(p)
        if r is None:
            return E_BADREF
        f = self.files[r["path"]]
        if not f["access"] & 0x01:
            return E_ACCESS
        buf, want = self.w(p + 2), self.w(p + 4)
        data = f["data"]
        n = 0
        while n < want and r["mark"] < len(data):
            b = data[r["mark"]]
            self.setm(buf + n, b)
            r["mark"] += 1
            n += 1
            if r["mask"] and (b & r["mask"]) == r["nl"]:
                break
        self.setw(p + 6, n)
        return E_EOF if n == 0 and want > 0 else 0

    def cCB(self, p):  # WRITE
        r = self.ref(p)
        if r is None:
            return E_BADREF
        f = self.files[r["path"]]
        if not f["access"] & 0x02:
            return E_ACCESS
        buf, n = self.w(p + 2), self.w(p + 4)
        data = f["data"]
        for i in range(n):
            b = self.m(buf + i)
            if r["mark"] < len(data):
                data[r["mark"]] = b
            else:
                data.append(b)
            r["mark"] += 1
        self.setw(p + 6, n)
        return 0

    def close_or_flush(self, p, close):
        n = self.m(p + 1)
        if n == 0:
            level = self.m(0xBF94)
            for k in [k for k, r in self.refs.items() if r["level"] >= level]:
                if close:
                    del self.refs[k]
            return 0
        if n not in self.refs:
            return E_BADREF
        if close:
            del self.refs[n]
        return 0

    def cCC(self, p):  # CLOSE
        return self.close_or_flush(p, True)

    def cCD(self, p):  # FLUSH
        return self.close_or_flush(p, False)

    def three(self, addr):
        return self.m(addr) | (self.m(addr + 1) << 8) | (self.m(addr + 2) << 16)

    def set_three(self, addr, v):
        self.setm(addr, v)
        self.setm(addr + 1, v >> 8)
        self.setm(addr + 2, v >> 16)

    def cCE(self, p):  # SET_MARK
        r = self.ref(p)
        if r is None:
            return E_BADREF
        pos = self.three(p + 2)
        if pos > len(self.files[r["path"]]["data"]):
            return E_RANGE
        r["mark"] = pos
        return 0

    def cCF(self, p):  # GET_MARK
        r = self.ref(p)
        if r is None:
            return E_BADREF
        self.set_three(p + 2, r["mark"])
        return 0

    def cD0(self, p):  # SET_EOF
        r = self.ref(p)
        if r is None:
            return E_BADREF
        f = self.files[r["path"]]
        if not f["access"] & 0x02:
            return E_ACCESS
        eof = self.three(p + 2)
        data = f["data"]
        if eof < len(data):
            del data[eof:]
        else:
            data.extend(bytes(eof - len(data)))
        r["mark"] = min(r["mark"], eof)
        return 0

    def cD1(self, p):  # GET_EOF
        r = self.ref(p)
        if r is None:
            return E_BADREF
        self.set_three(p + 2, len(self.files[r["path"]]["data"]))
        return 0

    def cD2(self, p):  # SET_BUF
        r = self.ref(p)
        if r is None:
            return E_BADREF
        buf = self.w(p + 2)
        if buf & 0xFF:
            return E_BADBUF
        r["buf"] = buf
        return 0

    def cD3(self, p):  # GET_BUF
        r = self.ref(p)
        if r is None:
            return E_BADREF
        self.setw(p + 2, r["buf"])
        return 0

    # System calls.

    def c40(self, p):  # ALLOC_INTERRUPT
        code = self.w(p + 2)
        if code == 0:
            return E_BADPARAM
        for n in range(1, 5):
            if n not in self.handlers:
                self.handlers[n] = code
                self.setm(p + 1, n)
                return 0
        return E_INTFULL

    def c41(self, p):  # DEALLOC_INTERRUPT
        n = self.m(p + 1)
        if n not in self.handlers:
            return E_BADPARAM
        del self.handlers[n]
        return 0

    def c65(self, p):  # QUIT
        if self.reject_quit is not None:
            return self.reject_quit
        if any(self.m(p + i) for i in range(1, 7)):
            return E_BADPARAM
        self.sim.quit = True
        return 0

    def block_call(self, p, write):
        unit, buf, block = self.m(p + 1), self.w(p + 2), self.w(p + 4)
        if unit != UNIT:
            return E_NODEV
        if block >= 280:
            return 0x2D
        if write:
            self.blocks[block] = bytes(self.m(buf + i) for i in range(512))
        else:
            data = self.blocks.get(block, bytes((block + i) & 0xFF for i in range(512)))
            for i in range(512):
                self.setm(buf + i, data[i])
        return 0

    def c80(self, p):  # READ_BLOCK
        return self.block_call(p, False)

    def c81(self, p):  # WRITE_BLOCK
        return self.block_call(p, True)

    def c82(self, p):  # GET_TIME
        date, time = self.clock
        self.setw(0xBF90, date)
        self.setw(0xBF92, time)
        return 0
