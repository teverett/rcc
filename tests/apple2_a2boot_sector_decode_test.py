"""Behaviorally tests buildApple2BootSector()'s own generated 6502 code
(src/bootloader/apple2/Apple2BootSector.cpp) against a synthetic Disk II
GCR nibble stream, on py65's 6502 core - tests/apple2_sim.py explicitly
doesn't model the Disk II controller's $C0E0-$C0EF soft switches, so this
is this project's own first behavioral coverage of that boot sector's
sector-search/GCR-decode loop, rather than only the structural/byte-layout
checks tests/apple2_boot_format_test.cpp already has.

Builds a small multi-sector --platform=6502-a2boot program through the real
rcc CLI, extracts its boot sector code and its own real data sectors
straight from the produced .dsk (so the "expected" bytes are the program's
own, not independently retyped), encodes those sectors into a synthetic GCR
nibble stream with this file's own from-scratch encoder (4-and-4 for the
address field, 6-and-2 forward-order for the data field - mirroring MAME's
real encoder, src/lib/formats/ap2_dsk.cpp's a2_16sect_format::load(), fetched
and read verbatim while finding the bugs below), and runs the extracted boot
sector code against that stream on a real py65 CPU core.

Two bugs this covers, both found and fixed in the same session as this test
(see docs/known-bugs.md's own `--format=a2boot` entry for the full writeup):

  - The address field's sector number was decoded straight from the first 2
    bytes after the D5 AA 96 prolog, which are actually the *volume* field
    (always 0xFE on a real disk) - the real field order is volume, track,
    sector, checksum, 2 bytes each. The decoded "sector number" never passed
    the in-range check, so every sector search restarted forever.
  - "remaining" (the sectors-left countdown) wasn't paired with any record
    of which physical sector numbers had actually been read, so re-seeing an
    already-read sector satisfied the countdown just as well as a new one -
    this test's own GCR stream deliberately re-presents sector 2 three times
    before sector 3 or 4 ever appear, which starves sectors 3/4 completely
    without the fix.

Does NOT cover (tracked separately in docs/known-bugs.md, still open): a
genuine MAME/real-Disk-II-timing issue where the boot sector's own 342-nibble
read loop loses sync against a *real* GCR track - this file's own encoder is
idealized (no self-sync timing variance), so it can't reproduce that by
itself; it exists to pin down the boot sector's own decode *logic*
independent of that.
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

# The 64 on-disk GCR byte values the standard DOS 3.3/ProDOS 6-and-2
# translate table produces, in 6-bit-index order - must match
# Apple2BootSector.cpp's own kGcrValidBytes exactly, since that's the table
# the boot sector's own decodeByte() searches.
GCR_TABLE = [
    0x96, 0x97, 0x9A, 0x9B, 0x9D, 0x9E, 0x9F, 0xA6, 0xA7, 0xAB, 0xAC, 0xAD, 0xAE, 0xAF, 0xB2, 0xB3,
    0xB4, 0xB5, 0xB6, 0xB7, 0xB9, 0xBA, 0xBB, 0xBC, 0xBD, 0xBE, 0xBF, 0xCB, 0xCD, 0xCE, 0xCF, 0xD3,
    0xD6, 0xD7, 0xD9, 0xDA, 0xDB, 0xDC, 0xDD, 0xDE, 0xDF, 0xE5, 0xE6, 0xE7, 0xE9, 0xEA, 0xEB, 0xEC,
    0xED, 0xEE, 0xEF, 0xF2, 0xF3, 0xF4, 0xF5, 0xF6, 0xF7, 0xF9, 0xFA, 0xFB, 0xFC, 0xFD, 0xFE, 0xFF,
]


def encode44(value):
    """4-and-4 encode of one byte into the 2 on-disk bytes a real address
    field holds - decoded = ((b1 << 1) | 1) & b2, the exact inverse of
    Apple2BootSector.cpp's own sector-number decode."""
    b1 = ((value >> 1) | 0xAA) & 0xFF
    b2 = (value | 0xAA) & 0xFF
    return [b1, b2]


def encode_6_and_2_field(true_values):
    """6-and-2 forward-order encode of a sequence of 6-bit "true" values
    (342 of them for a real data field: 86 secondary then 256 primary) into
    on-disk GCR bytes, with the same running-XOR dewhitening chain
    Apple2BootSector.cpp's own decode undoes."""
    prev = 0
    out = []
    for v in true_values:
        enc = (v ^ prev) & 0x3F
        out.append(GCR_TABLE[enc])
        prev = v
    return out


def encode_address_field(sector):
    return (
        [0xD5, 0xAA, 0x96]
        + encode44(0xFE)
        + encode44(0)
        + encode44(sector)
        + encode44(0xFE ^ 0 ^ sector)
        + [0xDE, 0xAA, 0xEB]
    )


def encode_data_field(sector_bytes):
    true_values = [0] * 86 + [b >> 2 for b in sector_bytes]
    return [0xD5, 0xAA, 0xAD] + encode_6_and_2_field(true_values)


def build_sector_stream(sector, sector_bytes, gap=6):
    return [0xFF] * gap + encode_address_field(sector) + [0xFF] * gap + encode_data_field(sector_bytes)


class Apple2ABootSectorDecodeTest(unittest.TestCase):
    def build_dsk(self, work):
        # Every byte distinct and non-zero (1..251, repeating), so a sector
        # that's silently never read (left at memory's own default 0) is a
        # real, detectable mismatch instead of a coincidental 0 == 0 match.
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

    def test_boot_sector_decodes_all_sectors_despite_repeated_reads(self):
        with tempfile.TemporaryDirectory() as tmp:
            dsk = self.build_dsk(Path(tmp))

        sector_count = dsk[0] - 1
        self.assertGreaterEqual(sector_count, 4, "test program should need at least 4 data sectors")
        boot_code = dsk[1:256]
        data_sectors = [dsk[256 + k * 256: 256 + (k + 1) * 256] for k in range(sector_count)]

        # Deliberately re-presents sector 2 three times before sectors 3/4
        # ever appear - without the already-seen-sector fix, "remaining"
        # reaches 0 from these repeats alone and sectors 3/4 are never read.
        physical_order = [1, 2, 2, 2, 3, 4] + list(range(5, sector_count + 1))
        revolution = []
        for secnum in physical_order:
            revolution += build_sector_stream(secnum, data_sectors[secnum - 1])
        stream = revolution * 20  # several simulated disk revolutions

        mem = bytearray(65536)
        mem[0x0801:0x0801 + len(boot_code)] = boot_code
        # A fresh bytearray already reads 0 at every address, including zero
        # page $02 ("remaining") - without this sentinel, the "has it
        # finished" check below would be true before the boot sector's own
        # code ever runs a single instruction to set it for real.
        mem[2] = 0xFF

        memory = ObservableMemory(subject=mem)
        read_index = [0]

        def read_q6l(address):
            value = stream[read_index[0] % len(stream)]
            read_index[0] += 1
            return value

        memory.subscribe_to_read(range(0xC0EC, 0xC0ED), read_q6l)

        cpu = MPU(memory=memory)
        cpu.pc = 0x0801

        max_steps = 20_000_000
        for _ in range(max_steps):
            if memory[2] == 0:  # "remaining" (zero page $02) reached 0
                break
            cpu.step()
        else:
            self.fail(f"boot sector never finished after {max_steps} steps - "
                      "regressed to a hang (e.g. the already-seen-sector check)")

        for k in range(sector_count):
            addr = 0x2000 + k * 256
            got = bytes(memory[addr:addr + 256])
            expected_high6 = bytes(b & 0xFC for b in data_sectors[k])
            got_high6 = bytes(b & 0xFC for b in got)
            self.assertEqual(
                got_high6, expected_high6,
                f"sector {k + 1}'s decoded high 6 bits don't match its real data "
                "(low 2 bits are masked out - see docs/known-bugs.md's own "
                "low-2-bits-discarded entry)",
            )


if __name__ == "__main__":
    unittest.main()
