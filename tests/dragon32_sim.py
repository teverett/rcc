"""Runs a linked --target=6809 flat binary as a Dragon 32 program on tests/m6809_cpu.py, for
tests/run_dragon32_rt_tests.sh and examples/6809-dragon32/test.py.

Builds on tests/coco_sim.py's model of the PIAs, SAM, the read-only ROM area and the state
BASIC leaves after CLOADM/LOADM and EXEC (the Dragon 32 wires the 6847 VDG, SAM, the PIA0
keyboard/joystick lines and the PIA1 DAC/VDG-control lines the same way). The Dragon-specific
parts, from Dragon Data's "Dragon 32 Information for Machine Code Users" and Smeed and
Sommerville's "Inside the Dragon":

  - PIA1 port A bit 1 is the printer strobe through an inverting buffer, idle at 0; a 0-to-1
    transition latches PIA0 port B's output into `printed`. PIA1 port B bit 0 is the printer
    busy input (`printer_busy` instructions of busy after each strobe, high while counting) and
    bit 2 reads 0 (32K RAM).
  - CA2 of PIA1 drives the cassette motor relay (`motor()`).
  - The BASIC IRQ handler advances the TIMER count at $0112-$0113 once per IRQ.
  - The ROM vectors at $A004 (CASSON), $A006 (RDBLK), $A008 (WRBLK) and $A00C (WRLDR) point at
    stand-ins that record each call in `cas_calls`, take blocks to read from `tape`
    ((type, bytes, error) tuples), mask IRQ and FIRQ as the ROM routines do, and overwrite every
    register the ROM documentation says the routine changes.
"""

from coco_sim import CocoSim, IRQ_HANDLER
from m6809_cpu import F, I

ROM_STUBS = {0xA004: 0xB100, 0xA006: 0xB110, 0xA008: 0xB120, 0xA00C: 0xB130}


class DragonSim(CocoSim):
    def __init__(self, path, irq_every=0):
        super().__init__(path, irq_every=irq_every)
        self.pia1.out[0] = 0x00
        self.printed = []
        self.printer_busy = 0
        self.busy_until = 0
        self.tape = []
        self.cas_calls = []
        for vec, stub in ROM_STUBS.items():
            self.mem[vec] = stub >> 8
            self.mem[vec + 1] = stub & 0xFF
        self.hooks = {
            IRQ_HANDLER: self._irq_timer,
            0xB100: self._casson,
            0xB110: self._rdblk,
            0xB120: self._wrblk,
            0xB130: self._wrldr,
        }

    def motor(self):
        return self.pia1.ctrl_line(0) == 1

    def timer(self):
        return (self.mem[0x0112] << 8) | self.mem[0x0113]

    # --- bus -----------------------------------------------------------------------------

    def read(self, addr):
        if 0xFF20 <= addr <= 0xFF3F and (addr & 3) == 2 and self.pia1.cr[1] & 0x04:
            busy = 1 if self.cpu.icount < self.busy_until else 0
            return (self.pia1.out[1] & self.pia1.ddr[1]) | (busy & ~self.pia1.ddr[1] & 0xFF)
        if 0xFF20 <= addr <= 0xFF3F and (addr & 3) == 0 and self.pia1.cr[0] & 0x04:
            return self.pia1.out[0] & self.pia1.ddr[0]
        return super().read(addr)

    def write(self, addr, value):
        strobe_before = self.pia1.out[0] & self.pia1.ddr[0] & 0x02
        super().write(addr, value)
        if 0xFF20 <= addr <= 0xFF3F and (addr & 3) == 0 and self.pia1.cr[0] & 0x04:
            strobe_after = self.pia1.out[0] & self.pia1.ddr[0] & 0x02
            if strobe_after and not strobe_before:
                if self.cpu.icount < self.busy_until:
                    raise AssertionError("strobed while the printer was busy")
                self.printed.append(self.pia0.out[1] & self.pia0.ddr[1])
                self.busy_until = self.cpu.icount + self.printer_busy

    # --- ROM stand-ins -------------------------------------------------------------------

    def _clobber(self, *regs):
        for r in regs:
            setattr(self.cpu, r, 0xA5A5 if r in ("x", "y", "u") else 0xA5)

    def _irq_timer(self):
        t = (self.timer() + 1) & 0xFFFF
        self.mem[0x0112] = t >> 8
        self.mem[0x0113] = t & 0xFF
        return False

    def _casson(self):
        self.cas_calls.append(("casson",))
        self.pia1.cr[0] |= 0x38
        self.cpu.cc |= I | F
        self._clobber("a", "b", "x")
        return True

    def _rdblk(self):
        buf = (self.mem[0x7E] << 8) | self.mem[0x7F]
        btype, data, err = self.tape.pop(0)
        self.mem[buf:buf + len(data)] = bytes(data)
        self.mem[0x7C] = btype
        self.mem[0x7D] = len(data)
        self.cas_calls.append(("rdblk", buf))
        self.cpu.cc |= I | F
        self._clobber("b", "x")
        self.cpu.x = (buf + len(data)) & 0xFFFF
        self.cpu.a = err
        return True

    def _wrblk(self):
        buf = (self.mem[0x7E] << 8) | self.mem[0x7F]
        n = self.mem[0x7D]
        self.cas_calls.append(("wrblk", self.mem[0x7C], bytes(self.mem[buf:buf + n])))
        self.cpu.cc |= I | F
        self._clobber("a", "b", "x", "y", "u")
        return True

    def _wrldr(self):
        self.cas_calls.append(("wrldr",))
        self.pia1.cr[0] |= 0x38
        self._clobber("a", "b", "x", "y", "u")
        return True

    # --- execution -----------------------------------------------------------------------

    def run(self, limit=3_000_000):
        cpu = self.cpu
        for _ in range(limit):
            hook = self.hooks.get(cpu.pc)
            if hook is not None and hook():
                cpu.pc = cpu.pull16("s")
                continue
            pc = cpu.pc
            cpu.step()
            if cpu.pc == pc:
                d = cpu.d
                return d - 0x10000 if d & 0x8000 else d
            if self.irq_every and cpu.icount % self.irq_every == 0 and not cpu.cc & I:
                cpu.irq()
                self.irqs += 1
        raise RuntimeError("program never reached the halt loop")
