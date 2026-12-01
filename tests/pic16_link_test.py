"""PIC16 separate compilation and memory-size limits, run on gpsim where a program links.

Usage: python3 tests/pic16_link_test.py [path/to/rcc]
"""

from pathlib import Path
import subprocess
import sys
import unittest


ROOT = Path(__file__).resolve().parents[1]
RCC = Path(sys.argv.pop(1) if len(sys.argv) > 1 else ROOT / "build/bin/rcc").resolve()
BUILD = ROOT / "build/pic16-link-tests"
SIM = ROOT / "tests/pic16_sim.py"

GLOBALS_C = """
int v = 0x1234;
int arr[3] = {1, 2, 3};
char tag = 90;
int get(int i) { return arr[i]; }
"""

MAIN_C = """
extern int v;
extern int arr[3];
extern char tag;
int get(int i);
int main() {
    arr[1] = 40;
    return (v == 0x1234) + arr[1] + get(2) * 100 + (tag == 90) * 1000;
}
"""

MAIN_OWN_GLOBAL_C = """
int w = 7;
int get(int i);
int main() { return w + get(0) * 10; }
"""


def run(args):
    return subprocess.run([str(RCC)] + [str(a) for a in args], capture_output=True, text=True)


def to_hex(raw, hex_path):
    data = raw.read_bytes()
    lines = []
    for i in range(0, len(data), 16):
        chunk = data[i:i + 16]
        total = len(chunk) + (i >> 8) + (i & 0xFF) + sum(chunk)
        lines.append(":%02X%04X00%s%02X" % (len(chunk), i, chunk.hex().upper(), -total & 0xFF))
    lines.append(":00000001FF")
    hex_path.write_text("\n".join(lines) + "\n")


class PIC16LinkTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        BUILD.mkdir(parents=True, exist_ok=True)

    def compile_obj(self, name, source):
        src = BUILD / f"{name}.c"
        src.write_text(source)
        obj = BUILD / f"{name}.o"
        result = run(["--target=pic16", "--format=coff", f"--out={obj}", src])
        self.assertEqual(result.returncode, 0, result.stderr)
        return obj

    def link_and_run(self, objects, extra=()):
        raw = BUILD / "linked.bin"
        raw.unlink(missing_ok=True)
        result = run(["--link", "--target=pic16", "--format=raw", *extra, f"--out={raw}", *objects])
        self.assertEqual(result.returncode, 0, result.stderr)
        hex_path = BUILD / "linked.hex"
        to_hex(raw, hex_path)
        sim = subprocess.run([sys.executable, str(SIM), str(hex_path)], capture_output=True, text=True)
        self.assertEqual(sim.returncode, 0, sim.stderr)
        return int(sim.stdout.split()[0])

    def test_globals_initialized_in_object_without_main(self):
        a = self.compile_obj("globals", GLOBALS_C)
        b = self.compile_obj("main", MAIN_C)
        self.assertEqual(self.link_and_run([a, b]), 1341)
        self.assertEqual(self.link_and_run([b, a]), 1341)

    def test_globals_initialized_with_gc_sections(self):
        a = self.compile_obj("globals_gc", GLOBALS_C)
        b = self.compile_obj("main_gc", MAIN_C)
        self.assertEqual(self.link_and_run([a, b], ["--gc-sections"]), 1341)

    def test_globals_in_both_objects_initialized(self):
        a = self.compile_obj("globals2", GLOBALS_C)
        b = self.compile_obj("main_own", MAIN_OWN_GLOBAL_C)
        self.assertEqual(self.link_and_run([a, b]), 17)

    def test_linked_globals_past_gpr_bank_rejected(self):
        a = self.compile_obj("big_a", "int big1[12];\n")
        b = self.compile_obj("big_b", "int big2[12];\nint main() { big2[11] = 7; return big2[11]; }\n")
        out = BUILD / "toobig.bin"
        out.unlink(missing_ok=True)
        result = run(["--link", "--target=pic16", "--format=raw", f"--out={out}", a, b])
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("file-register space exhausted", result.stderr)
        self.assertFalse(out.exists())

    def test_linked_globals_filling_gpr_bank_accepted(self):
        a = self.compile_obj("fit_a", "int fit1[4];\n")
        b = self.compile_obj("fit_b", "int fit2[4];\nint main() { fit2[3] = 9; fit1[0] = 1; return fit2[3] + fit1[0]; }\n")
        self.assertEqual(self.link_and_run([a, b]), 10)

    def test_program_larger_than_program_memory_rejected(self):
        body = "".join(f"    g = g * {i + 3} / {i + 2};\n" for i in range(40))
        src = BUILD / "huge.c"
        src.write_text("int g = 1;\nint main() {\n" + body + "    return g;\n}\n")
        out = BUILD / "huge.hex"
        out.unlink(missing_ok=True)
        result = run(["--target=pic16", "--format=hex", f"--out={out}", src])
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("program memory exhausted", result.stderr)
        self.assertIn("1024", result.stderr)
        self.assertFalse(out.exists())

    def test_linked_program_larger_than_program_memory_rejected(self):
        body = "".join(f"    g = g * {i + 3} / {i + 2};\n" for i in range(40))
        a = self.compile_obj("huge_a", "int g = 1;\nint work() {\n" + body + "    return g;\n}\n")
        b = self.compile_obj("huge_b", "int work();\nint main() { return work(); }\n")
        out = BUILD / "huge_linked.bin"
        out.unlink(missing_ok=True)
        result = run(["--link", "--target=pic16", "--format=raw", f"--out={out}", a, b])
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("program memory exhausted", result.stderr)
        self.assertFalse(out.exists())

    def test_object_mode_asm_literal_range_checked(self):
        src = BUILD / "objrange.c"
        src.write_text("int main() {\n    asm {\n        movlw 300\n    }\n    return 0;\n}\n")
        out = BUILD / "objrange.o"
        out.unlink(missing_ok=True)
        result = run(["--target=pic16", "--format=coff", f"--out={out}", src])
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("line 3:", result.stderr)
        self.assertIn("literal 300 doesn't fit in a byte", result.stderr)
        self.assertFalse(out.exists())

    def test_object_mode_asm_file_address_range_checked(self):
        src = BUILD / "objfile.c"
        src.write_text("int main() {\n    asm {\n        nop\n        movwf 0x80\n    }\n    return 0;\n}\n")
        out = BUILD / "objfile.o"
        out.unlink(missing_ok=True)
        result = run(["--target=pic16", "--format=coff", f"--out={out}", src])
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("line 4:", result.stderr)
        self.assertIn("file address 128 doesn't fit", result.stderr)
        self.assertFalse(out.exists())


if __name__ == "__main__":
    unittest.main()
