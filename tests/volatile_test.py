from pathlib import Path
import subprocess
import sys
import tempfile
import unittest


ROOT = Path(__file__).resolve().parents[1]
RCC = Path(sys.argv.pop(1) if len(sys.argv) > 1 else ROOT / "build/bin/rcc").resolve()


# 'volatile' must survive every optimizer pass that could otherwise drop,
# merge, or reorder a read/write (ConstantPropagation, LocalCSE,
# DeadStoreElimination, DeadCodeElimination, GuardNonNegative,
# InductionNonNegative - see each one's own isVolatile/readsVolatile check).
# These compile with --optimize and inspect --dump-ir's own text output
# directly, since a purely execution-based EXPECT test can't tell "volatile
# correctly respected" apart from "ignored but value-preserving anyway" -
# both give the same answer with no real external interference to observe.
class VolatileTest(unittest.TestCase):
    def dump_ir(self, workdir, source):
        (workdir / "prog.c").write_text(source)
        result = subprocess.run(
            [str(RCC), "--target=i386", "--optimize", "--dump-ir", "prog.c"],
            cwd=workdir, capture_output=True, text=True,
        )
        self.assertEqual(result.returncode, 0, result.stderr)
        return (workdir / "build/prog.ir").read_text()

    def test_read_not_constant_propagated(self):
        # Without 'volatile', ConstantPropagation collapses this whole
        # function to `return 10;` (confirmed separately) - two distinct
        # reads of x surviving instead proves its known-value cache was
        # never populated for a volatile slot.
        with tempfile.TemporaryDirectory() as tmp:
            ir = self.dump_ir(Path(tmp), """
                int main() {
                    volatile int x;
                    int a, b;
                    x = 5;
                    a = x;
                    b = x;
                    return a + b;
                }
            """)
            self.assertEqual(ir.count("= x#"), 2)
            self.assertNotIn("return 10;", ir)

    def test_overwritten_store_not_dropped(self):
        # DeadStoreElimination would otherwise drop the first store as
        # "overwritten with no read in between".
        with tempfile.TemporaryDirectory() as tmp:
            ir = self.dump_ir(Path(tmp), """
                int main() {
                    volatile int reg;
                    reg = 1;
                    reg = 2;
                    return 0;
                }
            """)
            self.assertIn("reg#0 = 1;", ir)
            self.assertIn("reg#0 = 2;", ir)

    def test_never_read_initializer_not_dropped(self):
        # DeadCodeElimination would otherwise drop both the declaration and
        # its initializer, since nothing reads x afterward.
        with tempfile.TemporaryDirectory() as tmp:
            ir = self.dump_ir(Path(tmp), """
                int main() {
                    volatile int x = 42;
                    return 0;
                }
            """)
            self.assertIn("= 42", ir)

    def test_global_and_param_parse_and_build(self):
        # 'volatile' on a global and a parameter - the same const/register-
        # style qualifier, just not yet extended to struct members (see
        # docs/language.md's "Volatile declarations" section).
        with tempfile.TemporaryDirectory() as tmp:
            work = Path(tmp)
            (work / "prog.c").write_text("""
                volatile int g_reg;
                int f(volatile int v) { return v + v; }
                int main() {
                    g_reg = 1;
                    g_reg = 2;
                    return f(3);
                }
            """)
            result = subprocess.run(
                [str(RCC), "--target=i386", "--optimize", "prog.c"],
                cwd=work, capture_output=True, text=True,
            )
            self.assertEqual(result.returncode, 0, result.stderr)


if __name__ == "__main__":
    unittest.main()
