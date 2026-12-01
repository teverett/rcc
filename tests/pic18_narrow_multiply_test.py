from pathlib import Path
import subprocess
import sys
import unittest


ROOT = Path(__file__).resolve().parents[1]
RCC = Path(sys.argv.pop(1) if len(sys.argv) > 1 else ROOT / "build/bin/rcc").resolve()
BUILD = ROOT / "build/pic18-narrow-multiply-tests"


def narrowMulSource(a, b):
    return """
unsigned char a;
unsigned char b;
unsigned int r;
int main() {
    a = %d;
    b = %d;
    r = a * b;
    return r;
}
""" % (a, b)


WIDE_MUL_SOURCE = """
int a;
int b;
int r;
int main() {
    a = 300;
    b = 7;
    r = a * b;
    return 0;
}
"""


def compileToAsm(source, path):
    path.write_text(source)
    out_path = path.with_suffix(".asm")
    result = subprocess.run(
        [str(RCC), "--target=pic18", "--format=asm", f"--out={out_path}", str(path)],
        capture_output=True, text=True,
    )
    return result, out_path


def compileToHex(source, path, out_path):
    path.write_text(source)
    result = subprocess.run(
        [str(RCC), "--target=pic18", "--format=hex", f"--out={out_path}", str(path)],
        capture_output=True, text=True,
    )
    return result


# Runs a hex image on gpsim's PIC18F2420 (tests/pic18_sim.py) and returns main's result, unsigned.
def runOnGpsim(hex_path):
    result = subprocess.run(
        [sys.executable, str(ROOT / "tests/pic18_sim.py"), "--unsigned", str(hex_path)],
        capture_output=True, text=True,
    )
    if result.returncode != 0:
        raise AssertionError(result.stdout + result.stderr)
    return int(result.stdout.split()[0])


class PIC18NarrowMultiplyTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        BUILD.mkdir(parents=True, exist_ok=True)

    def runAndGetResult(self, a, b, name):
        hex_path = BUILD / f"{name}.hex"
        result = compileToHex(narrowMulSource(a, b), BUILD / f"{name}.c", hex_path)
        self.assertEqual(result.returncode, 0, result.stderr)
        return runOnGpsim(hex_path)

    def test_unsigned_char_multiply_runs_and_produces_correct_result(self):
        for a, b in [(12, 13), (0, 200), (200, 0), (1, 1), (16, 16)]:
            with self.subTest(a=a, b=b):
                self.assertEqual(self.runAndGetResult(a, b, f"mul_{a}_{b}"), a * b)

    def test_unsigned_char_multiply_overflow_boundary_runs_and_produces_correct_result(self):
        # 255*255 = 65025, the largest value MULWF's 16-bit PRODH:PRODL result can ever
        # hold - exercises the boundary the generic 16x16 loop also has to get right.
        self.assertEqual(self.runAndGetResult(255, 255, "mul_255_255"), 255 * 255)

    def test_unsigned_char_multiply_uses_hardware_mulwf(self):
        _, asm_path = compileToAsm(narrowMulSource(12, 13), BUILD / "mul_asm_check.c")
        text = asm_path.read_text()
        self.assertIn("mulwf bc", text)
        self.assertIn("PRODL", text)
        self.assertIn("PRODH", text)

    def test_wide_multiply_does_not_use_mulwf(self):
        # A plain `int*int` multiply doesn't fit MULWF's 8x8->16 case, so the generic
        # shift-add loop (unaffected by this optimization) must still be used.
        result, asm_path = compileToAsm(WIDE_MUL_SOURCE, BUILD / "wide_mul.c")
        self.assertEqual(result.returncode, 0, result.stderr)
        text = asm_path.read_text()
        self.assertNotIn("mulwf", text)

    def test_signed_char_multiply_does_not_use_mulwf(self):
        # MULWF is an unsigned-only 8x8 multiply; a signed-char operand must keep using the
        # generic path since its negative-value bit pattern isn't what MULWF computes.
        source = """
char a;
char b;
int r;
int main() {
    a = -2;
    b = 3;
    r = a * b;
    return 0;
}
"""
        result, asm_path = compileToAsm(source, BUILD / "signed_mul.c")
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertNotIn("mulwf", asm_path.read_text())

    def test_wide_multiply_assembles_successfully(self):
        out_path = BUILD / "wide_mul.hex"
        result = compileToHex(WIDE_MUL_SOURCE, BUILD / "wide_mul2.c", out_path)
        self.assertEqual(result.returncode, 0, result.stderr)


if __name__ == "__main__":
    unittest.main()
