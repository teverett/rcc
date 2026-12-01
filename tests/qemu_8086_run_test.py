"""Tests for qemu_8086_run.py against real qemu-system-i386, with hand-assembled images.

Run: python3 tests/qemu_8086_run_test.py
"""

import os
import subprocess
import sys
import tempfile
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
RUN = os.path.join(HERE, "qemu_8086_run.py")


def run(image_bytes, *extra):
    with tempfile.NamedTemporaryFile(suffix=".bin", delete=False) as f:
        f.write(image_bytes)
        path = f.name
    try:
        return subprocess.run([sys.executable, "-I", RUN, path, *extra], capture_output=True, text=True,
                              timeout=60)
    finally:
        os.unlink(path)


# mov ax, 0x1234 ; 13 x nop ; hlt  - the hlt lands at offset 0x10, where the entry stub's is.
BARE = bytes.fromhex("b83412") + b"\x90" * 13 + b"\xf4"


class Qemu8086RunTest(unittest.TestCase):
    def test_bare_image_reports_ax_at_the_entry_stub_hlt(self):
        out = run(BARE)
        self.assertEqual(out.returncode, 0, out.stderr)
        self.assertIn("EAX=00001234", out.stdout)

    def test_bare_image_runs_with_segments_zero_and_interrupts_enabled(self):
        # mov ax, cs ; add ax, 7 ; sti ; 11 x nop ; hlt - timer interrupts reach the iret stub.
        image = bytes.fromhex("8cc8050700fb") + b"\x90" * 10 + b"\xf4"
        out = run(image)
        self.assertEqual(out.returncode, 0, out.stderr)
        self.assertIn("EAX=00000007", out.stdout)

    def test_bare_image_without_the_entry_stub_is_rejected(self):
        out = run(b"\x90" * 32)
        self.assertNotEqual(out.returncode, 0)
        self.assertIn("no hlt at 0x1010", out.stderr)

    def test_dos_program_exit_status_is_al(self):
        # mov ax, 0x4c2a ; int 0x21
        out = run(bytes.fromhex("b82a4ccd21"), "--mode", "dos")
        self.assertEqual(out.returncode, 0, out.stderr)
        self.assertIn("EXIT=42", out.stdout)

    def test_dos_call_that_is_not_terminate_fails(self):
        # mov ax, 0x0900 ; int 0x21  (print string, not terminate)
        out = run(bytes.fromhex("b80009cd21"), "--mode", "dos")
        self.assertNotEqual(out.returncode, 0)
        self.assertIn("not 0x4C", out.stderr)

    def test_program_that_never_finishes_times_out(self):
        out = run(b"\xeb\xfe" + b"\x90" * 14 + b"\xf4", "--timeout", "2")
        self.assertNotEqual(out.returncode, 0)
        self.assertIn("qemu_8086_run:", out.stderr)


if __name__ == "__main__":
    unittest.main()
