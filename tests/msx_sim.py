"""An MSX1 model for running rcc --target=z80-msx cartridge images on z80-python.

MsxSim(path) loads a linked `--format=raw` (or padded `msxrom`) cartridge image at $4000, checks
its "AB" header and starts the CPU at the header's INIT address, as the BIOS does. run() steps the
CPU until it reaches a `JP` to itself (the entry sequence's halt loop) and returns HL, main's
return value, as an unsigned 16-bit number.

Memory (MSX2 Technical Handbook, Chapter 1 Figure 1.4 and Chapter 2 section 3.1): page 0 is the
BIOS ROM, pages 1 and 2 ($4000-$BFFF) the cartridge, page 3 ($C000-$FFFF) RAM with the BIOS work
area from $F380. Writes to $0000-$BFFF are ignored and counted in `rom_writes`. RAM below $F380
starts filled with `ram_fill`, since RAM contents are undefined at power-on; the work area holds
the defaults the Red Book's memory map chapter lists for the variables modeled here.

No BIOS ROM image is used. Instead, when the CPU reaches a BIOS entry point that this model
implements, the call is logged in `calls` as (name, a, bc, de, hl), the routine's documented
effect is applied to the modeled machine (input/output registers and flags per the Handbook's
Appendix 1 BIOS listing), every register the listing says the routine may change but does not
return a result in is overwritten with junk, and the routine returns. Reaching any other address
below $4000 raises an error.

Modeled machine state: `screen` (every character CHPUT displayed), `cursor` (POSIT), `keys`
(characters CHGET/CHSNS see), `stick`, `trig`, `paddle`, `pad`, `matrix` (keyboard rows), the
TMS9918A's `vdp_regs`, `vdp_status` and 16KB `vram`, `display` (DISSCR/ENASCR), `screen_mode`,
the PSG's `psg` registers, `printer` output with `printer_ready`, the cassette's `tape_in` bytes,
`tape_out` log and `motor`, `caps`, `sound_bit`, `slot_reg` and `slots` (RDSLT/WRSLT memory).
"""

import sys

from z80_python import Z80CPU

FORCLR, BAKCLR, BDRCLR = 0xF3E9, 0xF3EA, 0xF3EB
SCRMOD = 0xFCAF
JIFFY = 0xFC9E
PATBAS, ATRBAS = 0xF926, 0xF928
JUNK = 0xA5

CARRY, ZERO = 0x01, 0x40


class MsxSim:
    def __init__(self, path, ram_fill=0x55):
        data = open(path, "rb").read()
        if data[:2] != b"AB":
            raise ValueError("image doesn't start with the AB cartridge header")
        self.mem = bytearray(0x10000)
        self.mem[0x4000:0x4000 + min(len(data), 0x8000)] = data[:0x8000]
        for a in range(0xC000, 0xF380):
            self.mem[a] = ram_fill
        self.rom_writes = 0
        self.mem[FORCLR], self.mem[BAKCLR], self.mem[BDRCLR] = 15, 4, 4
        self.mem[PATBAS:PATBAS + 2] = bytes([0x00, 0x38])
        self.mem[ATRBAS:ATRBAS + 2] = bytes([0x00, 0x1B])

        self.calls = []
        self.screen = []
        self.cursor = (1, 1)
        self.keys = []
        self.ctrl_stop = False
        self.stick = [0, 0, 0]
        self.trig = [0, 0, 0, 0, 0]
        self.paddle = [0] * 13
        self.pad = [0] * 8
        self.matrix = [0xFF] * 11
        self.vdp_regs = [0] * 8
        self.vdp_status = 0
        self.vram = bytearray(0x4000)
        self.display = True
        self.screen_mode = 0
        self.colors_applied = None
        self.graphics_text = []
        self.sprites_cleared = False
        self.fnkeys = "default"
        self.beeps = 0
        self.cls_count = 0
        self.psg = [0] * 16
        self.printer = []
        self.printer_ready = True
        self.tape_in = []
        self.tape_header_ok = True
        self.tape_out = []
        self.motor = 0
        self.caps = 0
        self.sound_bit = 0
        self.slot_reg = 0xF0
        self.slots = {}

        self.cpu = Z80CPU(self.read, self.write, read_port=lambda p: 0xFF, write_port=lambda p, v: None)
        self.cpu.pc = data[2] | (data[3] << 8)
        self.cpu.sp = 0xF380

        self.bios = {
            0x000C: ("RDSLT", self.b_rdslt), 0x0014: ("WRSLT", self.b_wrslt),
            0x003E: ("INIFNK", self.b_inifnk), 0x0041: ("DISSCR", self.b_disscr),
            0x0044: ("ENASCR", self.b_enascr), 0x0047: ("WRTVDP", self.b_wrtvdp),
            0x004A: ("RDVRM", self.b_rdvrm), 0x004D: ("WRTVRM", self.b_wrtvrm),
            0x0056: ("FILVRM", self.b_filvrm), 0x0059: ("LDIRMV", self.b_ldirmv),
            0x005C: ("LDIRVM", self.b_ldirvm), 0x005F: ("CHGMOD", self.b_chgmod),
            0x0062: ("CHGCLR", self.b_chgclr), 0x0069: ("CLRSPR", self.b_clrspr),
            0x006C: ("INITXT", lambda: self.set_mode(0)), 0x006F: ("INIT32", lambda: self.set_mode(1)),
            0x0072: ("INIGRP", lambda: self.set_mode(2)), 0x0075: ("INIMLT", lambda: self.set_mode(3)),
            0x0084: ("CALPAT", self.b_calpat), 0x0087: ("CALATR", self.b_calatr),
            0x008A: ("GSPSIZ", self.b_gspsiz), 0x008D: ("GRPPRT", self.b_grpprt),
            0x0090: ("GICINI", self.b_gicini), 0x0093: ("WRTPSG", self.b_wrtpsg),
            0x0096: ("RDPSG", self.b_rdpsg), 0x009C: ("CHSNS", self.b_chsns),
            0x009F: ("CHGET", self.b_chget), 0x00A2: ("CHPUT", self.b_chput),
            0x00A5: ("LPTOUT", self.b_lptout), 0x00A8: ("LPTSTT", self.b_lptstt),
            0x00B7: ("BREAKX", self.b_breakx), 0x00C0: ("BEEP", self.b_beep),
            0x00C3: ("CLS", self.b_cls), 0x00C6: ("POSIT", self.b_posit),
            0x00CC: ("ERAFNK", lambda: self.set_fnkeys("hidden")),
            0x00CF: ("DSPFNK", lambda: self.set_fnkeys("shown")),
            0x00D5: ("GTSTCK", self.b_gtstck), 0x00D8: ("GTTRIG", self.b_gttrig),
            0x00DB: ("GTPAD", self.b_gtpad), 0x00DE: ("GTPDL", self.b_gtpdl),
            0x00E1: ("TAPION", self.b_tapion), 0x00E4: ("TAPIN", self.b_tapin),
            0x00E7: ("TAPIOF", lambda: self.tape_out.append("read-end")),
            0x00EA: ("TAPOON", self.b_tapoon), 0x00ED: ("TAPOUT", self.b_tapout),
            0x00F0: ("TAPOOF", lambda: self.tape_out.append("write-end")),
            0x00F3: ("STMOTR", self.b_stmotr), 0x0132: ("CHGCAP", self.b_chgcap),
            0x0135: ("CHGSND", self.b_chgsnd), 0x0138: ("RSLREG", self.b_rslreg),
            0x013E: ("RDVDP", self.b_rdvdp), 0x0141: ("SNSMAT", self.b_snsmat),
            0x0156: ("KILBUF", self.b_kilbuf),
        }

    # --- memory and registers ---------------------------------------------------

    def read(self, addr):
        return self.mem[addr & 0xFFFF]

    def write(self, addr, value):
        addr &= 0xFFFF
        if addr < 0xC000:
            self.rom_writes += 1
        else:
            self.mem[addr] = value & 0xFF

    def word(self, addr):
        return self.mem[addr] | (self.mem[addr + 1] << 8)

    @property
    def hl(self):
        return (self.cpu.h << 8) | self.cpu.l

    @hl.setter
    def hl(self, v):
        self.cpu.h, self.cpu.l = (v >> 8) & 0xFF, v & 0xFF

    @property
    def de(self):
        return (self.cpu.d << 8) | self.cpu.e

    @property
    def bc(self):
        return (self.cpu.b << 8) | self.cpu.c

    def set_flag(self, mask, on):
        f = self.flags()
        self.cpu.f = (f | mask) if on else (f & ~mask & 0xFF)

    def flags(self):
        return int(self.cpu.f)

    def trash(self, *regs):
        for r in regs:
            setattr(self.cpu, r, JUNK)

    # --- BIOS routines ------------------------------------------------------------

    def b_chput(self):
        self.screen.append(self.cpu.a)

    def b_chget(self):
        self.cpu.a = self.keys.pop(0) if self.keys else 0

    def b_chsns(self):
        self.trash("a")
        self.set_flag(ZERO, not self.keys)

    def b_kilbuf(self):
        self.keys = []
        self.trash("h", "l")

    def b_cls(self):
        if self.flags() & ZERO:
            self.cls_count += 1
        self.trash("a", "b", "c", "d", "e")

    def b_posit(self):
        self.cursor = (self.cpu.h, self.cpu.l)
        self.trash("a")

    def b_beep(self):
        self.beeps += 1
        self.trash("a", "b", "c", "d", "e", "h", "l")

    def b_breakx(self):
        self.trash("a")
        self.set_flag(CARRY, self.ctrl_stop)

    def b_inifnk(self):
        self.set_fnkeys("default")

    def set_fnkeys(self, state):
        self.fnkeys = state
        self.trash("a", "b", "c", "d", "e", "h", "l")

    def b_snsmat(self):
        self.cpu.a = self.matrix[self.cpu.a]
        self.trash("c")

    def b_gtstck(self):
        self.cpu.a = self.stick[self.cpu.a]
        self.trash("b", "c", "d", "e", "h", "l")

    def b_gttrig(self):
        self.cpu.a = 0xFF if self.trig[self.cpu.a] else 0

    def b_gtpad(self):
        self.cpu.a = self.pad[self.cpu.a]
        self.trash("b", "c", "d", "e", "h", "l")

    def b_gtpdl(self):
        self.cpu.a = self.paddle[self.cpu.a]
        self.trash("b", "c", "d", "e", "h", "l")

    def b_wrtvdp(self):
        self.vdp_regs[self.cpu.c & 7] = self.cpu.b
        self.trash("a", "b", "c")

    def b_rdvdp(self):
        self.cpu.a = self.vdp_status

    def b_wrtvrm(self):
        self.vram[self.hl & 0x3FFF] = self.cpu.a

    def b_rdvrm(self):
        self.cpu.a = self.vram[self.hl & 0x3FFF]

    def b_filvrm(self):
        for i in range(self.bc):
            self.vram[(self.hl + i) & 0x3FFF] = self.cpu.a
        self.trash("a", "b", "c")

    def b_ldirvm(self):
        for i in range(self.bc):
            self.vram[(self.de + i) & 0x3FFF] = self.read(self.hl + i)
        self.trash("a", "b", "c", "d", "e", "h", "l")

    def b_ldirmv(self):
        for i in range(self.bc):
            self.write(self.de + i, self.vram[(self.hl + i) & 0x3FFF])
        self.trash("a", "b", "c", "d", "e", "h", "l")

    def b_disscr(self):
        self.display = False
        self.trash("a", "b", "c")

    def b_enascr(self):
        self.display = True
        self.trash("a", "b", "c", "d", "e", "h", "l")

    def set_mode(self, mode):
        self.screen_mode = mode
        self.mem[SCRMOD] = mode
        self.trash("a", "b", "c", "d", "e", "h", "l")

    def b_chgmod(self):
        self.set_mode(self.cpu.a)

    def b_chgclr(self):
        self.colors_applied = (self.cpu.a, self.mem[FORCLR], self.mem[BAKCLR], self.mem[BDRCLR])
        self.trash("a", "b", "c", "d", "e", "h", "l")

    def b_grpprt(self):
        self.graphics_text.append(self.cpu.a)

    def b_clrspr(self):
        self.sprites_cleared = True
        self.trash("a", "b", "c", "d", "e", "h", "l")

    def big_sprites(self):
        return bool(self.vdp_regs[1] & 2)

    def b_calpat(self):
        self.hl = (self.word(PATBAS) + self.cpu.a * (32 if self.big_sprites() else 8)) & 0xFFFF
        self.trash("a", "d", "e")

    def b_calatr(self):
        self.hl = (self.word(ATRBAS) + self.cpu.a * 4) & 0xFFFF
        self.trash("a", "d", "e")

    def b_gspsiz(self):
        self.cpu.a = 32 if self.big_sprites() else 8
        self.set_flag(CARRY, self.big_sprites())

    def b_gicini(self):
        self.psg[8] = self.psg[9] = self.psg[10] = 0
        self.psg[7] = 0xB8
        self.trash("a", "b", "c", "d", "e", "h", "l")

    def b_wrtpsg(self):
        self.psg[self.cpu.a & 15] = self.cpu.e

    def b_rdpsg(self):
        self.cpu.a = self.psg[self.cpu.a & 15]

    def b_chgsnd(self):
        self.sound_bit = 1 if self.cpu.a else 0

    def b_lptout(self):
        if self.printer_ready:
            self.printer.append(self.cpu.a)
        self.set_flag(CARRY, not self.printer_ready)

    def b_lptstt(self):
        self.cpu.a = 0xFF if self.printer_ready else 0
        self.set_flag(ZERO, not self.printer_ready)

    def b_tapion(self):
        self.motor = 1
        self.trash("a", "b", "c", "d", "e", "h", "l")
        self.set_flag(CARRY, not self.tape_header_ok)

    def b_tapin(self):
        ok = bool(self.tape_in)
        self.cpu.a = self.tape_in.pop(0) if ok else JUNK
        self.trash("b", "c", "d", "e", "h", "l")
        self.set_flag(CARRY, not ok)

    def b_tapoon(self):
        self.motor = 1
        self.tape_out.append("long-header" if self.cpu.a else "short-header")
        self.trash("a", "b", "c", "d", "e", "h", "l")
        self.set_flag(CARRY, False)

    def b_tapout(self):
        self.tape_out.append(self.cpu.a)
        self.trash("a", "b", "c", "d", "e", "h", "l")
        self.set_flag(CARRY, False)

    def b_stmotr(self):
        a = self.cpu.a
        self.motor = (1 - self.motor) if a == 0xFF else a
        self.trash("a")

    def b_chgcap(self):
        self.caps = 1 if self.cpu.a else 0
        self.trash("a")

    def b_rslreg(self):
        self.cpu.a = self.slot_reg

    def b_rdslt(self):
        self.cpu.a = self.slots.get((self.cpu.a, self.hl), 0xFF)
        self.trash("b", "c", "d", "e")
        self.cpu.iff1 = self.cpu.iff2 = 0

    def b_wrslt(self):
        self.slots[(self.cpu.a, self.hl)] = self.cpu.e
        self.trash("a", "b", "c", "d")
        self.cpu.iff1 = self.cpu.iff2 = 0

    # --- running -----------------------------------------------------------------

    def run(self, max_steps=5_000_000):
        cpu = self.cpu
        for _ in range(max_steps):
            pc = cpu.pc
            if pc < 0x4000:
                if pc not in self.bios:
                    raise RuntimeError("call to unmodeled BIOS address $%04X" % pc)
                name, fn = self.bios[pc]
                self.calls.append((name, cpu.a, self.bc, self.de, self.hl))
                fn()
                cpu.pc = self.word(cpu.sp)
                cpu.sp = (cpu.sp + 2) & 0xFFFF
                continue
            cpu.step()
            if cpu.pc == pc and self.read(pc) == 0xC3 and self.word(pc + 1) == pc:
                return self.hl
        raise RuntimeError("never reached the halt loop")

    def names(self):
        return [c[0] for c in self.calls]


if __name__ == "__main__":
    sim = MsxSim(sys.argv[1])
    print(sim.run())
