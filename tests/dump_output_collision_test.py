from pathlib import Path
import subprocess
import sys
import tempfile
import unittest


ROOT = Path(__file__).resolve().parents[1]
RCC = Path(sys.argv.pop(1) if len(sys.argv) > 1 else ROOT / "build/bin/rcc").resolve()


# --dump-asm and --dump-ir write build/<name><ext> and build/<name>.ir next to the real output;
# an --out naming one of those files is refused instead of one silently overwriting the other.
class DumpOutputCollisionTest(unittest.TestCase):
    def run_rcc(self, workdir, *args):
        (workdir / "prog.c").write_text("int main() { return 3; }\n")
        return subprocess.run([str(RCC), *args, "prog.c"], cwd=workdir, capture_output=True, text=True)

    def test_out_is_dump_asm_file(self):
        with tempfile.TemporaryDirectory() as tmp:
            work = Path(tmp)
            result = self.run_rcc(work, "--target=pdp10", "--format=raw", "--dump-asm", "--out=build/prog.s10")
            self.assertNotEqual(result.returncode, 0)
            self.assertIn("is the file --dump-asm writes", result.stderr)
            self.assertFalse((work / "build/prog.s10").exists())

    def test_out_is_dump_asm_file_leaves_nothing_on_disk_for_s_input_too(self):
        # Same collision as test_out_is_dump_asm_file, but through a .s input
        # (compileOneFile()'s other branch).
        with tempfile.TemporaryDirectory() as tmp:
            scratch = Path(tmp)
            (scratch / "prog.c").write_text("int main() { return 3; }\n")
            dump = subprocess.run(
                [str(RCC), "--target=pdp10", "--format=asm", "--dump-asm", "prog.c"],
                cwd=scratch, capture_output=True, text=True,
            )
            self.assertEqual(dump.returncode, 0, dump.stderr)
            asm_text = (scratch / "build/prog.s10").read_text()

        with tempfile.TemporaryDirectory() as tmp:
            work = Path(tmp)
            (work / "other.s").write_text(asm_text)
            result = subprocess.run(
                [str(RCC), "--target=pdp10", "--format=raw", "--dump-asm", "--out=build/other.s10",
                 "other.s"],
                cwd=work, capture_output=True, text=True,
            )
            self.assertNotEqual(result.returncode, 0)
            self.assertIn("is the file --dump-asm writes", result.stderr)
            self.assertFalse((work / "build/other.s10").exists())

    def test_out_is_dump_ir_file(self):
        with tempfile.TemporaryDirectory() as tmp:
            work = Path(tmp)
            result = self.run_rcc(work, "--target=pdp1", "--format=rim", "--dump-ir", "--out=./build/../build/prog.ir")
            self.assertNotEqual(result.returncode, 0)
            self.assertIn("is the file --dump-ir writes", result.stderr)

    def test_distinct_out_writes_both(self):
        with tempfile.TemporaryDirectory() as tmp:
            work = Path(tmp)
            result = self.run_rcc(work, "--target=pdp10", "--format=raw", "--dump-asm", "--out=prog.bin")
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertIn("fn_main", (work / "build/prog.s10").read_text())
            self.assertEqual((work / "prog.bin").stat().st_size % 5, 0)


if __name__ == "__main__":
    unittest.main()
