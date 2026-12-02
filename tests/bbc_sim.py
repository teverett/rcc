"""Runs a linked --target=6502 flat binary as a BBC Micro program on py65's
6502 core, for tests/run_bbc_rt_tests.sh.

The MOS ROM isn't distributed with this project, so each MOS call is a model
written from the BBC Microcomputer Advanced User Guide (AUG): its entry and
exit registers, carry flag and parameter-block layout.

By default each call is trapped at its fixed entry address ($FFCE-$FFF7).
With `vectored=True` the top page instead holds MOS 1.20's real entry code
(each vectored call a `JMP (vector)` through page 2, and OSASCI/OSNEWL the
short routine in front of OSWRCH), the page-2 vectors start out pointing at
the models, and the run fails as soon as a call or an interrupt goes through
a vector the program has overwritten. With `irq` set, a timer interrupt
dispatches through IRQ1V ($0204) every `irq` instructions, as the 100 Hz
system VIA timer does.

State a test can set or check:
  out        every byte written through OSWRCH (VDU codes included)
  vdu        each complete VDU control sequence, as a tuple (code, *params)
  keys       characters OSRDCH and INKEY return, in order
  keys_down  internal key numbers currently held (0 SHIFT, 1 CTRL, ...)
  lines      lines OSWORD 0 returns, in order
  escape     the Escape condition (mirrored in bit 7 of zero-page &FF)
  osbytes    every OSBYTE call as (A, X, Y)
  sysvars    OSBYTE &A6-&FF read/write variables
  time, interval_timer, adc, buttons, last_channel, buffers,
  fred/jim/sheila, sounds, envelopes, cli, pixels, palette, chardefs,
  files (name -> {load, exec, data, attr}), loads (OSFILE &FF destinations),
  title, boot, filing_system, command_tail, flushed
"""

from py65.devices.mpu6502 import MPU
from py65.memory import ObservableMemory

CARRY = 1

ENTRIES = {
    0xFFCE: ("OSFIND", 0x21C), 0xFFD1: ("OSGBPB", 0x21A), 0xFFD4: ("OSBPUT", 0x218),
    0xFFD7: ("OSBGET", 0x216), 0xFFDA: ("OSARGS", 0x214), 0xFFDD: ("OSFILE", 0x212),
    0xFFE0: ("OSRDCH", 0x210), 0xFFEE: ("OSWRCH", 0x20E), 0xFFF1: ("OSWORD", 0x20C),
    0xFFF4: ("OSBYTE", 0x20A), 0xFFF7: ("OSCLI", 0x208),
}
OSASCI, OSNEWL = 0xFFE3, 0xFFE7
VECTOR_NAMES = {
    0x200: "USERV", 0x202: "BRKV", 0x204: "IRQ1V", 0x206: "IRQ2V", 0x208: "CLIV", 0x20A: "BYTEV",
    0x20C: "WORDV", 0x20E: "WRCHV", 0x210: "RDCHV", 0x212: "FILEV", 0x214: "ARGSV", 0x216: "BGETV",
    0x218: "BPUTV", 0x21A: "GBPBV", 0x21C: "FINDV", 0x21E: "FSCV", 0x220: "EVNTV", 0x222: "UPTV",
    0x224: "NETV", 0x226: "VDUV", 0x228: "KEYV", 0x22A: "INSV", 0x22C: "REMV", 0x22E: "CNPV",
    0x230: "IND1V", 0x232: "IND2V", 0x234: "IND3V",
}
MODEL_BASE = 0xE000  # the vectors point at MODEL_BASE + (vector - $0200)

# Number of parameter bytes after each VDU code (AUG / User Guide VDU summary).
VDU_PARAMS = {1: 1, 17: 1, 18: 2, 19: 5, 22: 1, 23: 9, 24: 8, 25: 5, 28: 4, 29: 4, 31: 2}
MODE_HIMEM = {0: 0x3000, 1: 0x3000, 2: 0x3000, 3: 0x4000, 4: 0x5800, 5: 0x5800, 6: 0x6000, 7: 0x7C00}


class VectorClobbered(RuntimeError):
    pass


def s16(v):
    return v - 0x10000 if v >= 0x8000 else v


class BbcSim:
    def __init__(self, path, base=0x1900, vectored=False, irq=0):
        self.mem = ObservableMemory()
        self.mpu = MPU(memory=self.mem)
        data = open(path, "rb").read()
        for i, b in enumerate(data):
            self.mem[base + i] = b
        self.base = base
        self.vectored = vectored
        self.irq = irq
        self.irqs = 0
        self.out = []
        self.vdu = []
        self.pending = []
        self.keys = []
        self.keys_down = set()
        self.lines = []
        self.escape = False
        self.osbytes = []
        self.sysvars = {}
        self.time = 0
        self.interval_timer = 0
        self.adc = [0, 0, 0, 0, 0]
        self.buttons = 0
        self.last_channel = 0
        self.buffers = {n: [] for n in range(9)}
        self.fred, self.jim, self.sheila = {}, {}, {}
        self.sounds, self.envelopes, self.cli = [], [], []
        self.mode = 7
        self.tx, self.ty = 0, 0
        self.screen = {}
        self.gcur, self.gprev = (0, 0), (0, 0)
        self.pixels = {}
        self.palette = {}
        self.chardefs = {}
        self.cursor_on = True
        self.vdu_status = 0
        self.files = {}
        self.handles = {}
        self.title, self.boot = "", 0
        self.filing_system = 4
        self.command_tail = 0
        self.flushed = []
        self.loads = []
        self.stream_in = 0
        self.stream_out = 0
        self.oshwm = 0x1900
        m = self.mem
        if vectored:
            for vec in VECTOR_NAMES:
                target = MODEL_BASE + (vec - 0x200)
                m[vec], m[vec + 1] = target & 0xFF, target >> 8
            for addr, (_, vec) in ENTRIES.items():
                m[addr], m[addr + 1], m[addr + 2] = 0x6C, vec & 0xFF, vec >> 8
            # MOS 1.20 OSASCI/OSNEWL: CMP #&0D, BNE OSWRCH, LDA #&0A, JSR OSWRCH, LDA #&0D.
            code = [0xC9, 0x0D, 0xD0, 0x07, 0xA9, 0x0A, 0x20, 0xEE, 0xFF, 0xA9, 0x0D]
            for i, b in enumerate(code):
                m[OSASCI + i] = b
        self.models = {}
        for addr, (name, vec) in ENTRIES.items():
            fn = getattr(self, name.lower())
            self.models[MODEL_BASE + (vec - 0x200) if vectored else addr] = fn
        if not vectored:
            self.models[OSASCI] = self.osasci
            self.models[OSNEWL] = self.osnewl

    # --- helpers ---

    def word(self, addr):
        return self.mem[addr] | (self.mem[addr + 1] << 8)

    def long(self, addr):
        return sum(self.mem[addr + i] << (8 * i) for i in range(4))

    def put_word(self, addr, v):
        self.mem[addr], self.mem[addr + 1] = v & 0xFF, (v >> 8) & 0xFF

    def put_long(self, addr, v, n=4):
        for i in range(n):
            self.mem[addr + i] = (v >> (8 * i)) & 0xFF

    def cr_string(self, addr):
        s = []
        while self.mem[addr] != 13:
            s.append(chr(self.mem[addr]))
            addr += 1
            if len(s) > 255:
                raise RuntimeError("unterminated CR string")
        return "".join(s)

    def xy(self):
        return self.mpu.x | (self.mpu.y << 8)

    def carry(self, on):
        if on:
            self.mpu.p |= CARRY
        else:
            self.mpu.p &= ~CARRY & 0xFF

    def _rts(self):
        mpu = self.mpu
        sp = mpu.sp
        lo = self.mem[0x100 + ((sp + 1) & 0xFF)]
        hi = self.mem[0x100 + ((sp + 2) & 0xFF)]
        mpu.sp = (sp + 2) & 0xFF
        mpu.pc = (((hi << 8) | lo) + 1) & 0xFFFF

    def check_vector(self, vec):
        expected = MODEL_BASE + (vec - 0x200)
        got = self.word(vec)
        if got != expected:
            raise VectorClobbered("%s at $%04X was overwritten: $%04X instead of $%04X"
                                  % (VECTOR_NAMES[vec], vec, got, expected))

    # --- character output and VDU ---

    def oswrch(self):
        c = self.mpu.a
        self.out.append(c)
        if self.pending:
            self.pending.append(c)
            if len(self.pending) == VDU_PARAMS[self.pending[0]] + 1:
                seq, self.pending = tuple(self.pending), []
                self.vdu_command(seq)
            return
        if c in VDU_PARAMS:
            self.pending = [c]
            return
        if 32 <= c < 127:
            self.screen[(self.tx, self.ty)] = c
            self.tx += 1
            return
        self.vdu.append((c,))
        if c == 8:
            self.tx = max(0, self.tx - 1)
        elif c == 10:
            self.ty += 1
        elif c == 11:
            self.ty = max(0, self.ty - 1)
        elif c == 13:
            self.tx = 0
        elif c == 12:
            self.screen, self.tx, self.ty = {}, 0, 0
        elif c == 30:
            self.tx, self.ty = 0, 0
        for on, off, bit in ((2, 3, 0x01), (14, 15, 0x04), (5, 4, 0x20), (21, 6, 0x80)):
            if c == on:
                self.vdu_status |= bit
            elif c == off:
                self.vdu_status &= ~bit & 0xFF

    def vdu_command(self, seq):
        self.vdu.append(seq)
        code, p = seq[0], seq[1:]
        if code == 22:
            self.mode, self.screen, self.tx, self.ty = p[0], {}, 0, 0
        elif code == 31:
            self.tx, self.ty = p[0], p[1]
        elif code == 25:
            x, y = s16(p[1] | p[2] << 8), s16(p[3] | p[4] << 8)
            if not p[0] & 4:
                x, y = self.gcur[0] + x, self.gcur[1] + y
            self.gprev, self.gcur = self.gcur, (x, y)
        elif code == 19:
            self.palette[p[0]] = p[1]
        elif code == 23:
            if p[0] == 1:
                self.cursor_on = p[1] != 0
            else:
                self.chardefs[p[0]] = list(p[1:])

    def osasci(self):
        if self.mpu.a == 13:
            self.osnewl()
        else:
            self.oswrch()

    def osnewl(self):
        a = self.mpu.a
        for c in (10, 13):
            self.mpu.a = c
            self.oswrch()
        self.mpu.a = a

    # --- input ---

    def sync_escape(self):
        self.mem[0xFF] = (self.mem[0xFF] & 0x7F) | (0x80 if self.escape else 0)

    def osrdch(self):
        if self.keys:
            self.mpu.a = self.keys.pop(0)
            self.carry(False)
        elif self.escape:
            self.mpu.a = 27
            self.carry(True)
        else:
            raise RuntimeError("OSRDCH with no keys left")

    def oscli(self):
        self.cli.append(self.cr_string(self.xy()))

    # --- OSBYTE ---

    def osbyte(self):
        mpu = self.mpu
        a, x, y = mpu.a, mpu.x, mpu.y
        self.osbytes.append((a, x, y))
        if a == 0:
            if x == 0:
                raise RuntimeError("OSBYTE 0 with X=0 raises a BRK error")
            mpu.x = 1
        elif a == 2:
            mpu.x, self.stream_in = (1 if self.stream_in == 1 else 0), x
        elif a == 3:
            mpu.x, self.stream_out = self.stream_out, x
        elif a in (4, 11, 12, 16, 17, 19, 119):
            pass
        elif a == 15:
            self.flushed.append(("class", x))
            for n in (range(9) if x == 0 else [0]):
                self.buffers[n] = []
        elif a == 21:
            self.flushed.append(("buffer", x))
            self.buffers[x] = []
        elif a == 117:
            mpu.x = self.vdu_status
        elif a == 121:
            if x & 0x80:
                mpu.x = x if (x & 0x7F) in self.keys_down else x & 0x7F
            else:
                down = sorted(k for k in self.keys_down if k >= x)
                mpu.x = down[0] if down else 0xFF
        elif a == 124:
            self.escape = False
        elif a == 125:
            self.escape = True
        elif a == 126:
            mpu.x = 0xFF if self.escape else 0
            self.escape = False
        elif a == 127:
            name, ptr = self.handles[x]
            mpu.x = 0xFF if ptr >= len(self.files[name]["data"]) else 0
        elif a == 128:
            if x == 0:
                mpu.x, mpu.y = self.buttons, self.last_channel
            elif 1 <= x <= 4:
                mpu.x, mpu.y = self.adc[x] & 0xFF, self.adc[x] >> 8
            else:
                n = 255 - x
                mpu.x = len(self.buffers[n]) if n in (0, 1) else 64 - len(self.buffers[n])
        elif a == 129:
            if y == 0xFF and x >= 0x80:
                pressed = (x ^ 0xFF) in self.keys_down
                mpu.x = mpu.y = 0xFF if pressed else 0
            elif self.keys:
                mpu.x, mpu.y = self.keys.pop(0), 0
                self.carry(False)
            elif self.escape:
                mpu.y = 27
                self.carry(True)
            else:
                mpu.y = 0xFF
                self.carry(True)
        elif a == 131:
            mpu.x, mpu.y = self.oshwm & 0xFF, self.oshwm >> 8
        elif a in (132, 133):
            h = MODE_HIMEM[self.mode if a == 132 else x]
            mpu.x, mpu.y = h & 0xFF, h >> 8
        elif a == 134:
            mpu.x, mpu.y = self.tx, self.ty
        elif a == 135:
            mpu.x, mpu.y = self.screen.get((self.tx, self.ty), 0), self.mode
        elif a == 138:
            self.buffers[x].append(y)
        elif a == 145:
            if self.buffers[x]:
                mpu.y = self.buffers[x].pop(0)
                self.carry(False)
            else:
                self.carry(True)
        elif 146 <= a <= 151:
            page = (self.fred, self.jim, self.sheila)[(a - 146) // 2]
            if a % 2 == 0:
                mpu.y = page.get(x, 0)
            else:
                page[x] = y
        elif a >= 0xA6:
            old = self.sysvars.get(a, 0)
            self.sysvars[a] = (old & y) ^ x
            mpu.x, mpu.y = old, self.sysvars.get(a + 1, 0)
        else:
            raise RuntimeError("unmodeled OSBYTE %d" % a)
        self.sync_escape()

    # --- OSWORD ---

    def osword(self):
        mpu = self.mpu
        a, blk = mpu.a, self.xy()
        m = self.mem
        if a == 0:
            buf, maxlen, lo, hi = self.word(blk), m[blk + 2], m[blk + 3], m[blk + 4]
            if not self.lines:
                if not self.escape:
                    raise RuntimeError("OSWORD 0 with no lines left")
                self.carry(True)
                return
            text = [c for c in self.lines.pop(0).encode() if lo <= c <= hi][:maxlen]
            for i, c in enumerate(text):
                m[buf + i] = c
            m[buf + len(text)] = 13
            mpu.y = len(text)
            self.carry(False)
        elif a in (1, 3):
            self.put_long(blk, self.time if a == 1 else self.interval_timer, 5)
        elif a in (2, 4):
            v = sum(m[blk + i] << (8 * i) for i in range(5))
            if a == 2:
                self.time = v
            else:
                self.interval_timer = v
        elif a == 5:
            m[blk + 4] = m[self.word(blk)]
        elif a == 6:
            m[self.word(blk)] = m[blk + 4]
        elif a == 7:
            self.sounds.append(tuple(s16(self.word(blk + i)) for i in range(0, 8, 2)))
        elif a == 8:
            self.envelopes.append(tuple(m[blk + i] for i in range(14)))
        elif a == 9:
            x, y = s16(self.word(blk)), s16(self.word(blk + 2))
            on = 0 <= x < 1280 and 0 <= y < 1024
            m[blk + 4] = self.pixels.get((x, y), 0) if on else 0xFF
        elif a == 10:
            c = m[blk]
            rows = self.chardefs.get(c, [(c + i) & 0xFF for i in range(1, 9)])
            for i in range(8):
                m[blk + 1 + i] = rows[i]
        elif a == 11:
            m[blk + 1] = self.palette.get(m[blk], m[blk])
            m[blk + 2] = m[blk + 3] = m[blk + 4] = 0
        elif a == 12:
            self.palette[m[blk]] = m[blk + 1]
        elif a == 13:
            for i, v in enumerate(self.gprev + self.gcur):
                self.put_word(blk + 2 * i, v)
        else:
            raise RuntimeError("unmodeled OSWORD %d" % a)

    # --- filing system ---

    def osfind(self):
        mpu = self.mpu
        if mpu.a == 0:
            if mpu.y == 0:
                self.handles = {}
            else:
                del self.handles[mpu.y]
            return
        name = self.cr_string(self.xy())
        mode = mpu.a & 0xC0
        if mode == 0x80:
            self.files[name] = {"load": 0, "exec": 0, "data": bytearray(), "attr": 0}
        elif name not in self.files:
            mpu.a = 0
            return
        h = 0x11
        while h in self.handles:
            h += 1
        self.handles[h] = [name, 0]
        mpu.a = h

    def osbget(self):
        name, ptr = self.handles[self.mpu.y]
        data = self.files[name]["data"]
        if ptr >= len(data):
            self.mpu.a = 0xFE
            self.carry(True)
            return
        self.mpu.a = data[ptr]
        self.handles[self.mpu.y][1] = ptr + 1
        self.carry(False)

    def put_byte(self, h, b):
        name, ptr = self.handles[h]
        data = self.files[name]["data"]
        while len(data) < ptr:
            data.append(0)
        if ptr == len(data):
            data.append(b)
        else:
            data[ptr] = b
        self.handles[h][1] = ptr + 1

    def osbput(self):
        self.put_byte(self.mpu.y, self.mpu.a)

    def osargs(self):
        mpu = self.mpu
        a, zp, h = mpu.a, mpu.x, mpu.y
        if h == 0:
            if a == 0:
                mpu.a = self.filing_system
            elif a == 1:
                self.put_long(zp, self.command_tail)
            elif a == 0xFF:
                self.flushed.append(("osargs", 0))
            return
        name, ptr = self.handles[h]
        if a == 0:
            self.put_long(zp, ptr)
        elif a == 1:
            self.handles[h][1] = self.long(zp)
        elif a == 2:
            self.put_long(zp, len(self.files[name]["data"]))
        elif a == 0xFF:
            self.flushed.append(("osargs", h))

    def osgbpb(self):
        mpu = self.mpu
        a, blk = mpu.a, self.xy()
        m = self.mem
        h, addr, count, ptr = m[blk], self.long(blk + 1), self.long(blk + 5), self.long(blk + 9)
        done = 0
        if a in (1, 2, 3, 4):
            if a in (1, 3):
                self.handles[h][1] = ptr
            name = self.handles[h][0]
            data = self.files[name]["data"]
            while done < count:
                if a <= 2:
                    self.put_byte(h, m[addr + done])
                else:
                    p = self.handles[h][1]
                    if p >= len(data):
                        break
                    m[addr + done] = data[p]
                    self.handles[h][1] = p + 1
                done += 1
            ptr = self.handles[h][1]
        elif a in (5, 6, 7):
            if a == 5:
                out = [len(self.title)] + list(self.title.encode()) + [self.boot]
            else:
                out = [1, ord("0"), 1, ord("$")]
            for i, b in enumerate(out):
                m[addr + i] = b
            self.put_long(blk + 1, addr + len(out))
            self.carry(False)
            return
        elif a == 8:
            names = sorted(self.files)
            pos = addr
            while done < count and ptr < len(names):
                n = names[ptr].encode()
                m[pos] = len(n)
                for i, b in enumerate(n):
                    m[pos + 1 + i] = b
                pos += 1 + len(n)
                ptr += 1
                done += 1
            addr = pos - done
        else:
            raise RuntimeError("unmodeled OSGBPB %d" % a)
        self.put_long(blk + 1, addr + done)
        self.put_long(blk + 5, count - done)
        self.put_long(blk + 9, ptr)
        self.carry(done < count)

    def osfile(self):
        mpu = self.mpu
        a, blk = mpu.a, self.xy()
        m = self.mem
        name = self.cr_string(self.word(blk))
        f = self.files.get(name)
        if a == 0:
            start, end = self.long(blk + 10) & 0xFFFF, self.long(blk + 14) & 0xFFFF
            self.files[name] = {"load": self.long(blk + 2), "exec": self.long(blk + 6),
                                "data": bytearray(m[i] for i in range(start, end)), "attr": 0}
            mpu.a = 1
            return
        if f is None:
            if a == 0xFF:
                raise RuntimeError("OSFILE load of missing file %r raises 'File not found'" % name)
            mpu.a = 0
            return
        if a == 0xFF:
            dest = f["load"] if m[blk + 6] != 0 else self.word(blk + 2)
            self.loads.append(dest)
            for i, b in enumerate(f["data"]):
                m[dest + i] = b
        elif a in (1, 2):
            f["load"] = self.long(blk + 2)
        if a in (1, 3):
            f["exec"] = self.long(blk + 6)
        if a in (1, 4):
            f["attr"] = m[blk + 14]
        if a == 6:
            del self.files[name]
        if a in (5, 6, 0xFF):
            self.put_long(blk + 2, f["load"])
            self.put_long(blk + 6, f["exec"])
            self.put_long(blk + 10, len(f["data"]))
            self.put_long(blk + 14, f["attr"])
        mpu.a = 1

    # --- execution ---

    def run(self, steps=3_000_000):
        mpu = self.mpu
        mpu.pc = self.base
        self.sync_escape()
        for i in range(steps):
            if self.irq and i % self.irq == self.irq - 1:
                self.irqs += 1
                self.time += 1
                if self.vectored:
                    self.check_vector(0x204)
            pc = mpu.pc
            if pc in self.models:
                self.models[pc]()
                self._rts()
                continue
            if self.vectored and pc in ENTRIES:
                self.check_vector(ENTRIES[pc][1])
            elif pc >= 0xC000 and not (self.vectored and OSASCI <= pc < 0xFFEE):
                raise RuntimeError("jumped to unmodeled OS address $%04X" % pc)
            mpu.step()
            if mpu.pc == pc:
                return s16(self.word(2))
        raise RuntimeError("simulator never reached the halt loop")
