from pathlib import Path
import subprocess
import sys
import tempfile
import unittest


ROOT = Path(__file__).resolve().parents[1]
RCC = Path(sys.argv.pop(1) if len(sys.argv) > 1 else ROOT / "build/bin/rcc").resolve()


# M6502Codegen::generate() writes its "org"/zero-page-equate header (and, in
# whole-program mode, the _start/halt entry sequence) before any per-file
# code range is recorded, so perFileAsm() used to drop it from every
# --dump-asm file instead of attributing it to the file defining main (the
# documented contract - see Codegen.h's own perFileAsm() comment, and
# Pdp7Codegen.cpp's own generate() for a backend that already follows it).
# The dumped .s was then missing the equates (and the entry sequence in
# whole-program mode), so feeding it back in as a .s source assembled
# "successfully" but produced a binary with the wrong addresses for the
# fp/sp/ac/etc. runtime scratch cells.
class M6502DumpAsmRoundtripTest(unittest.TestCase):
    def run_rcc(self, cwd, *args):
        return subprocess.run([str(RCC), *[str(a) for a in args]], cwd=cwd, capture_output=True, text=True)

    def test_whole_program_dump_asm_round_trips_to_identical_binary(self):
        with tempfile.TemporaryDirectory() as tmp:
            work = Path(tmp)
            (work / "prog.c").write_text("int main() { return 7; }\n")
            direct = work / "direct.bin"
            result = self.run_rcc(work, "--target=6502", "--format=raw", f"--out={direct}", "prog.c")
            self.assertEqual(result.returncode, 0, result.stderr)

            dump = self.run_rcc(work, "--target=6502", "--format=asm", "--dump-asm", "prog.c")
            self.assertEqual(dump.returncode, 0, dump.stderr)
            dumped_s = work / "build/prog.s65"
            self.assertIn("org ", dumped_s.read_text())
            self.assertIn("_start:", dumped_s.read_text())

            reassembled = work / "prog.s"
            reassembled.write_text(dumped_s.read_text())
            from_s = work / "from_s.bin"
            result = self.run_rcc(work, "--target=6502", "--format=raw", f"--out={from_s}", "prog.s")
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertEqual(direct.read_bytes(), from_s.read_bytes())

    def test_separate_compile_dump_asm_round_trips_to_identical_object_and_links(self):
        with tempfile.TemporaryDirectory() as tmp:
            work = Path(tmp)
            (work / "prog.c").write_text("int main() { return 7; }\n")
            direct_obj = work / "direct.o"
            result = self.run_rcc(work, "--platform=6502-raw", f"--out={direct_obj}", "prog.c")
            self.assertEqual(result.returncode, 0, result.stderr)

            dump_obj = work / "dump.o"
            dump = self.run_rcc(work, "--platform=6502-raw", "--dump-asm", f"--out={dump_obj}", "prog.c")
            self.assertEqual(dump.returncode, 0, dump.stderr)
            dumped_s = work / "build/prog.s65"
            self.assertIn("org 0", dumped_s.read_text())
            self.assertIn("ac = 2", dumped_s.read_text())

            reassembled = work / "prog.s"
            reassembled.write_text(dumped_s.read_text())
            from_s_obj = work / "from_s.o"
            result = self.run_rcc(work, "--platform=6502-raw", f"--out={from_s_obj}", "prog.s")
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertEqual(direct_obj.read_bytes(), from_s_obj.read_bytes())

            linked = work / "from_s.bin"
            link = self.run_rcc(work, "--link", "--platform=6502-raw", f"--out={linked}", "from_s.o")
            self.assertEqual(link.returncode, 0, link.stderr)

            direct_linked = work / "direct.bin"
            link2 = self.run_rcc(work, "--link", "--platform=6502-raw", f"--out={direct_linked}", "direct.o")
            self.assertEqual(link2.returncode, 0, link2.stderr)
            self.assertEqual(linked.read_bytes(), direct_linked.read_bytes())


if __name__ == "__main__":
    unittest.main()
