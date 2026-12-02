"""Runs a linked --target=6809 flat binary as a Dragon 64 program on tests/m6809_cpu.py, for
tests/run_dragon64_rt_tests.sh and examples/6809-dragon64/test.py.

Builds on tests/dragon32_sim.py's model (PIAs, SAM, printer port, motor relay, TIMER-counting
IRQ and stand-ins for BASIC's cassette routines). The Dragon 64 additions, from Smeed and
Sommerville's "Inside the Dragon" (appendix 5 and the PIA1 register notes) and the Rockwell
R6551 data sheet:

  - PIA1 port B bit 2 is an output selecting the BASIC ROM (1 32K mode, 0 64K mode); BASIC
    leaves the data direction register at $FC and the bit at 1. Every write that drives the bit
    to 0 is counted in `rom_switches`.
  - The 6551 ACIA at $FF04-$FF07, mirrored through $FF1F wherever address bit 2 is set (PIA0
    takes the addresses where it is clear). A byte written to the data register leaves
    TDRE clear for `tx_delay` instructions, or until `cts_high_until`, whichever is later, and
    then lands in `serial_out`; writing it while TDRE is clear is an error. `serial_in` holds
    (byte, ready_at_instruction) pairs to receive; reading the data register takes the first
    ready one and clears the error bits. Writing the status register is a programmed reset
    (command bits 4-0 and the overrun flag cleared). `acia_irq_enabled` records any command
    register value that would let the ACIA raise an IRQ.
  - `mode64=True` models BASIC in 64K mode: SAM map type 1, so $8000-$FEFF is RAM, and the
    indirect jump table at $E000 (holding the cassette stand-ins) instead of $A000. In 32K mode
    $A000-$A001 holds POLCAT's ROM address ($8006) and the $E000 area reads as zeros; in 64K
    mode the $A000 area is RAM holding zeros. Writes to $A000 (dragon64_basic_64k()'s probe) are
    counted in `probe_writes` rather than `rom_writes`.
"""

from dragon32_sim import DragonSim, ROM_STUBS

ACIA_TX_DELAY = 40


class Dragon64Sim(DragonSim):
    def __init__(self, path, irq_every=0, mode64=False):
        super().__init__(path, irq_every=irq_every)
        self.mode64 = mode64
        self.pia1.ddr[1] = 0xFC
        self.pia1.out[1] = 0x04
        self.rom_switches = 0
        self.probe_writes = 0
        self.acia_control = 0x98
        self.acia_command = 0x0B
        self.acia_tdr = None
        self.acia_tx_at = 0
        self.overrun = False
        self.errors = 0
        self.tx_delay = ACIA_TX_DELAY
        self.cts_high_until = 0
        self.serial_out = []
        self.serial_in = []
        self.acia_irq_enabled = False
        for vec in ROM_STUBS:
            self.mem[vec] = 0
            self.mem[vec + 1] = 0
        self.mem[0xA000] = 0x80
        self.mem[0xA001] = 0x06
        if mode64:
            self.mem[0xA000] = 0
            self.mem[0xA001] = 0
            for vec, stub in ROM_STUBS.items():
                v = vec + 0x4000
                self.mem[v] = stub >> 8
                self.mem[v + 1] = stub & 0xFF
        else:
            for vec, stub in ROM_STUBS.items():
                self.mem[vec] = stub >> 8
                self.mem[vec + 1] = stub & 0xFF

    def rom_select(self):
        return (self.pia1.out[1] & self.pia1.ddr[1] & 0x04) >> 2

    # --- ACIA ----------------------------------------------------------------------------

    def _acia_tick(self):
        if self.acia_tdr is not None and self.cpu.icount >= self.acia_tx_at:
            self.serial_out.append(self.acia_tdr)
            self.acia_tdr = None

    def _rx_ready(self):
        return bool(self.serial_in) and self.cpu.icount >= self.serial_in[0][1]

    def acia_status(self):
        self._acia_tick()
        st = self.errors
        if self.overrun:
            st |= 0x04
        if self._rx_ready():
            st |= 0x08
        if self.acia_tdr is None:
            st |= 0x10
        return st

    def _acia_read(self, reg):
        if reg == 0:
            if not self._rx_ready():
                return 0
            byte, _ = self.serial_in.pop(0)
            self.errors = 0
            self.overrun = False
            return byte
        if reg == 1:
            return self.acia_status()
        if reg == 2:
            return self.acia_command
        return self.acia_control

    def _acia_write(self, reg, value):
        if reg == 0:
            self._acia_tick()
            if self.acia_tdr is not None:
                raise AssertionError("wrote the ACIA's transmit register while it was full")
            self.acia_tdr = value
            self.acia_tx_at = max(self.cpu.icount + self.tx_delay, self.cts_high_until)
        elif reg == 1:
            self.acia_command &= 0xE0
            self.overrun = False
        elif reg == 2:
            self.acia_command = value
        else:
            self.acia_control = value
        cmd = self.acia_command
        if cmd & 0x01 and (not cmd & 0x02 or (cmd & 0x0C) == 0x04):
            self.acia_irq_enabled = True

    # --- bus -----------------------------------------------------------------------------

    def read(self, addr):
        if 0xFF00 <= addr <= 0xFF1F and addr & 4:
            return self._acia_read(addr & 3)
        if self.mode64 and 0x8000 <= addr <= 0xFEFF:
            return self.mem[addr]
        return super().read(addr)

    def write(self, addr, value):
        if 0xFF00 <= addr <= 0xFF1F and addr & 4:
            self._acia_write(addr & 3, value)
            return
        if self.mode64 and 0x8000 <= addr <= 0xFEFF:
            if addr == 0xA000:
                self.probe_writes += 1
            self.mem[addr] = value
            return
        if addr == 0xA000:
            self.probe_writes += 1
            return
        super().write(addr, value)
        if 0xFF20 <= addr <= 0xFF3F and (addr & 3) == 2 and self.pia1.cr[1] & 0x04:
            if self.pia1.ddr[1] & 0x04 and not value & 0x04:
                self.rom_switches += 1
