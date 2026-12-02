"""Runs a linked --target=6809-vectrex cartridge image on tests/m6809_cpu.py, for
tests/run_vectrex_rt_tests.sh, tests/m6809_link_test.py and examples/6809-vectrex.

The project has no Vectrex BIOS ROM image, so the BIOS ($E000-$FFFF) is modelled by stand-ins at
the entry points src/rt/vectrex/ calls. Each stand-in checks the entry conditions the commented
BIOS disassembly (Bruce Tomlin and Fred Taft, revised by Christopher Salomon: bios.asm and
VECTREX.INC from playvectrex.com/designit/chrissalo/) gives for that routine, chiefly DP, records
the call with its register arguments, applies the routine's documented effect on registers and
BIOS RAM, and overwrites every register the listing says the routine trashes. What this verifies
is the calling sequence: the address called, the registers and RAM set up before the call, and
how the result is read back. It does not verify the analog display, the sound chip or real BIOS
timing.

Machine state at cartridge entry follows the BIOS: Init_OS_RAM has cleared $C800-$C87A, pointed
the random seed pointer ($C87B) at $C87D, set the dot dwell ($C828) to 5, the refresh time
($C83D) to $7530 and the joystick mux flags ($C81F-$C822) to 1, 3, 5, 7; Init_VIA has set the
scale factor ($D004) to $7F; the start-up screen has set the text size ($C82A) to -8, $48; DP is
$D0 and S is Vec_Default_Stk ($CBEA). Execution starts where the BIOS jumps: the byte after the
$00 that ends the cartridge header's title list.

The cartridge area ($0000-$7FFF) is writable here and writes to it are counted in
`cartridge_writes`: rcc places globals and its scratch cells in the cartridge image (see
docs/known-bugs.md), which real hardware cannot write. Writes to $CBEB-$CBFF (the high score,
the RAM interrupt vectors and the cold-start flag) are counted in `bios_ram_writes`.
"""

from m6809_cpu import CPU6809

WAIT_RECAL = 0xF192
READ_BTNS = 0xF1BA
JOY_ANALOG = 0xF1F5
JOY_DIGITAL = 0xF1F8
SOUND_BYTE = 0xF256
CLEAR_SOUND = 0xF272
DO_SOUND = 0xF289
INTENSITY_A = 0xF2AB
DOT_D = 0xF2C3
MOVETO_D = 0xF312
RESET0REF = 0xF354
PRINT_STR_D = 0xF37A
MOV_DRAW_VLC_A = 0xF3AD
DRAW_VLC = 0xF3CE
DRAW_LINE_D = 0xF3DF
RANDOM = 0xF517
INIT_MUSIC_CHK = 0xF687


def s8(v):
    v &= 0xFF
    return v - 0x100 if v & 0x80 else v


class VectrexSim:
    def __init__(self, path, music_frames=3):
        self.mem = bytearray(0x10000)
        data = open(path, "rb").read()
        self.mem[0:len(data)] = data
        self.cartridge_writes = 0
        self.bios_ram_writes = 0
        self.calls = []
        self.pen = (0, 0)
        # Buttons down (bit layout of $C80F) for each Read_Btns call: an int, or a list consumed
        # one entry per call.
        self.buttons = 0
        self.joystick = {}
        self.psg = [0] * 15
        self.random_values = []
        self.music_frames = music_frames
        self.music_played = 0

        m = self.mem
        m[0xC87B], m[0xC87C] = 0xC8, 0x7D
        m[0xC87D] = 1
        m[0xC828] = 5
        m[0xC83D], m[0xC83E] = 0x30, 0x75
        m[0xC81F:0xC823] = bytes([1, 3, 5, 7])
        m[0xD004] = 0x7F
        m[0xC82A], m[0xC82B] = 0xF8, 0x48

        self.cpu = CPU6809(self.read, self.write)
        self.cpu.pc = self._entry()
        self.cpu.s = 0xCBEA
        self.cpu.dp = 0xD0
        self.hooks = {
            WAIT_RECAL: self._wait_recal,
            READ_BTNS: self._read_btns,
            JOY_ANALOG: lambda: self._joy(True),
            JOY_DIGITAL: lambda: self._joy(False),
            SOUND_BYTE: self._sound_byte,
            CLEAR_SOUND: self._clear_sound,
            DO_SOUND: self._do_sound,
            INTENSITY_A: self._intensity_a,
            DOT_D: self._dot_d,
            MOVETO_D: self._moveto_d,
            RESET0REF: self._reset0ref,
            PRINT_STR_D: self._print_str_d,
            MOV_DRAW_VLC_A: self._mov_draw_vlc_a,
            DRAW_VLC: self._draw_vlc,
            DRAW_LINE_D: self._draw_line_d,
            RANDOM: self._random,
            INIT_MUSIC_CHK: self._init_music_chk,
        }

    def _entry(self):
        if bytes(self.mem[0:5]) != b"g GCE":
            raise AssertionError("no 'g GCE' cartridge header at $0000")
        u = 11 + 2
        while self.mem[u] != 0:
            u += 4
            while not self.mem[u] & 0x80:
                u += 1
            u += 1
        return u + 1

    # --- bus -----------------------------------------------------------------------------

    def read(self, addr):
        return self.mem[addr & 0xFFFF]

    def write(self, addr, value):
        addr &= 0xFFFF
        if addr < 0x8000:
            self.cartridge_writes += 1
        elif 0xCBEB <= addr <= 0xCBFF:
            self.bios_ram_writes += 1
        elif addr >= 0xE000:
            raise AssertionError("write to BIOS ROM at $%04X" % addr)
        self.mem[addr] = value & 0xFF

    def word(self, addr):
        return (self.mem[addr] << 8) | self.mem[addr + 1]

    def of(self, kind):
        return [c[1:] for c in self.calls if c[0] == kind]

    # --- BIOS stand-ins ------------------------------------------------------------------

    def _need_dp(self, name, dp=0xD0):
        if self.cpu.dp != dp:
            raise AssertionError("%s called with DP=$%02X, needs $%02X" % (name, self.cpu.dp, dp))

    def _clobber(self, *regs):
        for r in regs:
            setattr(self.cpu, r, 0xA5A5 if r in ("x", "y", "u") else 0xA5)

    def _move(self, x, y):
        self.pen = (self.pen[0] + x, self.pen[1] + y)

    def _check0ref(self):
        if self.mem[0xC824]:
            self.pen = (0, 0)

    def _wait_recal(self):
        n = (self.word(0xC825) + 1) & 0xFFFF
        self.mem[0xC825], self.mem[0xC826] = n >> 8, n & 0xFF
        self.cpu.dp = 0xD0
        self.pen = (0, 0)
        self.calls.append(("wait_recal",))
        self._clobber("a", "b", "x")
        return True

    def _reset0ref(self):
        self._need_dp("Reset0Ref")
        self.pen = (0, 0)
        self.calls.append(("reset0ref",))
        self._clobber("a", "b")
        return True

    def _intensity_a(self):
        self._need_dp("Intensity_a")
        self.mem[0xC827] = self.cpu.a
        self.calls.append(("intensity", self.cpu.a))
        self._clobber("a", "b")
        return True

    def _moveto_d(self):
        self._need_dp("Moveto_d")
        self._move(s8(self.cpu.b), s8(self.cpu.a))
        self.calls.append(("move", s8(self.cpu.b), s8(self.cpu.a), self.mem[0xD004]))
        self._clobber("a", "b")
        return True

    def _dot_d(self):
        self._need_dp("Dot_d")
        self._move(s8(self.cpu.b), s8(self.cpu.a))
        self.calls.append(("dot", self.pen[0], self.pen[1], self.mem[0xC828]))
        self._clobber("a", "b")
        return True

    def _line(self, y, x):
        start = self.pen
        self._move(s8(x), s8(y))
        self.calls.append(("line", start, self.pen, self.mem[0xD004]))

    def _draw_line_d(self):
        self._need_dp("Draw_Line_d")
        if self.mem[0xC823] != 0:
            raise AssertionError("Draw_Line_d called with $C823=%d, not 0" % self.mem[0xC823])
        self._line(self.cpu.a, self.cpu.b)
        self.cpu.x = (self.cpu.x + 2) & 0xFFFF
        self._check0ref()
        self._clobber("a", "b")
        return True

    def _draw_vlc(self):
        self._need_dp("Draw_VLc")
        x = self.cpu.x
        n = self.mem[x]
        x += 1
        for _ in range(n + 1):
            self._line(self.mem[x], self.mem[x + 1])
            x += 2
        self.cpu.x = x & 0xFFFF
        self.mem[0xC823] = 0
        self._check0ref()
        self._clobber("a", "b")
        return True

    def _mov_draw_vlc_a(self):
        self._need_dp("Mov_Draw_VLc_a")
        x = self.cpu.x
        n = self.mem[x]
        x += 1
        self._move(s8(self.mem[x + 1]), s8(self.mem[x]))
        self.calls.append(("move", self.pen[0], self.pen[1], self.mem[0xD004]))
        x += 2
        for _ in range(n):
            self._line(self.mem[x], self.mem[x + 1])
            x += 2
        self.cpu.x = x & 0xFFFF
        self.mem[0xC823] = 0
        self._check0ref()
        self._clobber("a", "b")
        return True

    def _print_str_d(self):
        self._need_dp("Print_Str_d")
        u = self.cpu.u
        text = bytearray()
        while not self.mem[u] & 0x80:
            text.append(self.mem[u])
            u += 1
        self.mem[0xD004] = 0x7F
        self.calls.append(("text", s8(self.cpu.b), s8(self.cpu.a), bytes(text),
                           s8(self.mem[0xC82A]), self.mem[0xC82B]))
        self.cpu.u = (u + 1) & 0xFFFF
        self.pen = (0, 0)
        self._clobber("a", "b", "x")
        return True

    def _read_btns(self):
        self._need_dp("Read_Btns")
        cur = (self.buttons.pop(0) if isinstance(self.buttons, list) else self.buttons) & 0xFF
        prev = self.mem[0xC80F]
        self.mem[0xC810] = prev
        self.mem[0xC80F] = cur
        t = cur & ~prev & 0xFF
        self.mem[0xC811] = t
        for i in range(8):
            self.mem[0xC812 + i] = t & (1 << i)
        self.calls.append(("read_btns",))
        self._clobber("b", "x")
        self.cpu.a = t
        return True

    def _joy(self, analog):
        self._need_dp("Joy_Analog" if analog else "Joy_Digital")
        for i in range(4):
            flag = self.mem[0xC81F + i]
            if not flag:
                continue
            v = self.joystick.get(flag, 0)
            if not analog:
                v = 0x40 if v >= 0x40 else (-0x40 if v <= -0x40 else 0)
            self.mem[0xC81B + i] = v & 0xFF
        self.mem[0xC823] = 0
        self.calls.append(("joy_analog" if analog else "joy_digital",))
        self._clobber("a", "b", "x")
        return True

    def _write_psg(self, reg, value):
        self.mem[0xC800 + reg] = value
        self.psg[reg] = value

    def _sound_byte(self):
        self._need_dp("Sound_Byte")
        if self.cpu.a > 14:
            raise AssertionError("Sound_Byte register %d out of range" % self.cpu.a)
        self._write_psg(self.cpu.a, self.cpu.b)
        self.calls.append(("sound_byte", self.cpu.a, self.cpu.b))
        self.cpu.x = 0xC800
        self._clobber("a", "b")
        return True

    def _clear_sound(self):
        self._need_dp("Clear_Sound")
        for reg in range(15):
            self._write_psg(reg, 0)
        self.mem[0xC83F:0xC84D] = bytes(14)
        self.mem[0xC845] = 0x3F
        self.calls.append(("clear_sound",))
        self._clobber("a", "b", "x")
        return True

    def _do_sound(self):
        self._need_dp("Do_Sound")
        for i, reg in enumerate(range(13, -1, -1)):
            value = self.mem[0xC83F + i]
            if value != self.mem[0xC800 + reg]:
                self._write_psg(reg, value)
        self.calls.append(("do_sound",))
        self._clobber("a", "b", "x", "u")
        return True

    def _init_music_chk(self):
        self._need_dp("Init_Music_chk", 0xC8)
        flag = self.mem[0xC856]
        if flag & 0x80:
            self.music_played += 1
            if self.music_played >= self.music_frames:
                self.mem[0xC856] = 0
            self.calls.append(("music_continue",))
        elif flag:
            self.mem[0xC856] = 0x80
            self.music_played = 0
            self.mem[0xC84D], self.mem[0xC84E] = 0xFC, 0x8D
            self.calls.append(("music_start", self.cpu.u))
        self._clobber("a", "b", "x", "y", "u")
        return True

    def _random(self):
        value = self.random_values.pop(0)
        self.calls.append(("random",))
        self.cpu.a = value
        return True

    # --- execution -----------------------------------------------------------------------

    # Runs until the program reaches the linker's halt loop and returns D (main's return value),
    # or, with `frames`, returns None once vectrex_wait_recal() has been called that many times.
    def run(self, limit=3_000_000, frames=None):
        cpu = self.cpu
        for _ in range(limit):
            hook = self.hooks.get(cpu.pc)
            if hook is not None:
                hook()
                cpu.pc = cpu.pull16("s")
                if frames is not None and len(self.of("wait_recal")) >= frames:
                    return None
                continue
            if cpu.pc >= 0xE000:
                raise AssertionError("call to unmodelled BIOS address $%04X" % cpu.pc)
            pc = cpu.pc
            cpu.step()
            if cpu.pc == pc:
                d = cpu.d
                return d - 0x10000 if d & 0x8000 else d
        raise RuntimeError("program never reached the halt loop")
