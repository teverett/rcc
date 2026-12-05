"""Behaviorally tests buildApple2BootSector()'s own generated 6502 code
(src/bootloader/apple2/Apple2BootSector.cpp) on py65's 6502 core.

This boot sector no longer does any GCR decoding of its own (see that file's
own header comment, and docs/known-bugs.md's own `--format=a2boot` entry for
the full story of why: the real Autostart ROM's own built-in sequential-
sector-read already decodes sectors 1..sectorCount into $0900, $0A00, ...
correctly - including their low 2 bits, which this boot sector's own earlier,
from-scratch GCR decoder never found room to reconstruct within its 256-byte
budget, silently turning every loaded byte into a different, essentially
random 6502 opcode). All this boot sector does now is copy those bytes from
$0900+ to the real entry address and jump there - this test places known
bytes at $0900+ directly (standing in for the real ROM's own prior decode)
and checks they land at the right destination.
"""

from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

from py65.devices.mpu6502 import MPU
from py65.memory import ObservableMemory

ROOT = Path(__file__).resolve().parents[1]
RCC = Path(sys.argv.pop(1) if len(sys.argv) > 1 else ROOT / "build/bin/rcc").resolve()

# The real, historical DOS 3.3 sector-skew table - independently duplicated here (not shared with
# src/fileformat/apple2boot/Apple2BootDisk.cpp's own copy) purely to recover a built .dsk's real,
# unskewed program bytes for this test's own use; this boot sector's own code under test never
# sees or cares about skew at all (see this file's own module docstring).
SKEW_TABLE = [0, 7, 14, 6, 13, 5, 12, 4, 11, 3, 10, 2, 9, 1, 8, 15]


class Apple2BootSectorCopyLoopTest(unittest.TestCase):
    def build_dsk(self, work):
        # Every byte distinct and non-zero (1..251, repeating), so a sector that's silently never
        # copied (left at memory's own default 0) is a real, detectable mismatch.
        pad_len = 1200
        pad_values = ", ".join(str((i % 251) + 1) for i in range(pad_len))
        (work / "prog.c").write_text(
            f"char pad[{pad_len}] = {{{pad_values}}};\n"
            "int main() { return pad[0]; }\n"
        )
        compile_result = subprocess.run(
            [str(RCC), "--target=6502", "--format=coff", "prog.c"],
            cwd=work, capture_output=True, text=True,
        )
        self.assertEqual(compile_result.returncode, 0, compile_result.stderr)
        link_result = subprocess.run(
            [str(RCC), "--link", "--platform=6502-a2boot", "--optimize",
             "--base=8192", "--out=prog.dsk", "build/prog.o"],
            cwd=work, capture_output=True, text=True,
        )
        self.assertEqual(link_result.returncode, 0, link_result.stderr)
        return (work / "prog.dsk").read_bytes()

    def test_boot_sector_copies_all_sectors_to_entry_address(self):
        with tempfile.TemporaryDirectory() as tmp:
            dsk = self.build_dsk(Path(tmp))

        sector_count = dsk[0] - 1
        self.assertGreaterEqual(sector_count, 4, "test program should need at least 4 data sectors")
        boot_code = dsk[1:256]

        # Recovers each program sector's own real (unskewed) bytes from the built .dsk - see this
        # file's own module docstring for why the skew itself doesn't matter to this test.
        program_sectors = [
            dsk[SKEW_TABLE[k] * 256: SKEW_TABLE[k] * 256 + 256] for k in range(1, sector_count + 1)
        ]

        mem = bytearray(65536)
        mem[0x0801:0x0801 + len(boot_code)] = boot_code
        # Stands in for the real ROM's own prior sequential-sector-read (this file's own module
        # docstring): sector k's own real bytes already sitting at $0900+(k-1)*0x100.
        for k, sector_bytes in enumerate(program_sectors):
            base = 0x0900 + k * 0x100
            mem[base:base + 256] = sector_bytes

        memory = ObservableMemory(subject=mem)
        cpu = MPU(memory=memory)
        cpu.pc = 0x0801

        for _ in range(200_000):
            if cpu.pc == 0x2000:
                break
            cpu.step()
        else:
            self.fail("boot sector never reached its own jump to entryAddress ($2000)")

        for k, sector_bytes in enumerate(program_sectors):
            addr = 0x2000 + k * 256
            got = bytes(memory[addr:addr + 256])
            self.assertEqual(
                got, bytes(sector_bytes),
                f"sector {k + 1} should have been copied from $0900+ to entryAddress unchanged",
            )

    def test_boot_sector_copies_exactly_sector_count_sectors_no_more(self):
        """A single-sector program: confirms the copy loop's own sector countdown (ldxi
        sectorCount) stops at exactly the right point, neither copying one page short nor
        overrunning into whatever comes after the last real sector at $0900+."""
        with tempfile.TemporaryDirectory() as tmp:
            dsk = self.build_dsk_single_sector(Path(tmp))

        sector_count = dsk[0] - 1
        self.assertEqual(sector_count, 1)
        boot_code = dsk[1:256]
        sector1 = dsk[SKEW_TABLE[1] * 256: SKEW_TABLE[1] * 256 + 256]

        mem = bytearray(65536)
        mem[0x0801:0x0801 + len(boot_code)] = boot_code
        mem[0x0900:0x0900 + 256] = sector1
        # A sentinel one page past the only real sector - the copy loop must never touch this,
        # confirming it stops after exactly 1 sector (ldxi 1), not 2 or more.
        sentinel = bytes([0xEE] * 256)
        mem[0x0A00:0x0A00 + 256] = sentinel

        memory = ObservableMemory(subject=mem)
        cpu = MPU(memory=memory)
        cpu.pc = 0x0801

        for _ in range(50_000):
            if cpu.pc == 0x2000:
                break
            cpu.step()
        else:
            self.fail("boot sector never reached its own jump to entryAddress ($2000)")

        self.assertEqual(bytes(memory[0x2000:0x2100]), bytes(sector1))
        self.assertEqual(
            bytes(memory[0x2100:0x2200]), bytes(256),
            "the copy loop must not have touched a second, nonexistent sector's own destination",
        )

    def build_dsk_single_sector(self, work):
        pad_values = ", ".join(str((i % 251) + 1) for i in range(60))
        (work / "prog.c").write_text(
            f"char pad[60] = {{{pad_values}}};\n"
            "int main() { return pad[0]; }\n"
        )
        compile_result = subprocess.run(
            [str(RCC), "--target=6502", "--format=coff", "prog.c"],
            cwd=work, capture_output=True, text=True,
        )
        self.assertEqual(compile_result.returncode, 0, compile_result.stderr)
        link_result = subprocess.run(
            [str(RCC), "--link", "--platform=6502-a2boot", "--optimize",
             "--base=8192", "--out=prog.dsk", "build/prog.o"],
            cwd=work, capture_output=True, text=True,
        )
        self.assertEqual(link_result.returncode, 0, link_result.stderr)
        return (work / "prog.dsk").read_bytes()


if __name__ == "__main__":
    unittest.main()
