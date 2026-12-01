from pathlib import Path
import subprocess
import sys
import unittest


ROOT = Path(__file__).resolve().parents[1]
RCC = Path(sys.argv.pop(1) if len(sys.argv) > 1 else ROOT / "build/bin/rcc").resolve()
BUILD = ROOT / "build/pdp11-link-tests"
sys.path.insert(0, str(ROOT / "tests"))

import pdp11_sim  # noqa: E402


MAIN = """extern int lib_total;
int lib_scale(int x);
int base = 3;
int table[3] = {10, 20, 30};
int main() {
    return base + table[2] + lib_total + lib_scale(4);
}
"""
LIB = """int lib_total = 40;
int factor = 100;
int lib_scale(int x) {
    return x * factor;
}
"""
EXPECTED = 3 + 30 + 40 + 400

# A PC-relative operand naming another object's symbol plus a constant (`g_lib_tab+4`), read and
# written from an asm block, and a call through `jsr pc,` to the other object.
ASM_MAIN = """extern int lib_tab[3];
int lib_get(int i);
int got;
int main() {
    asm {
        mov g_lib_tab+4,r1
        mov r1,g_got
        mov #7,g_lib_tab+2
    }
    return got * 100 + lib_get(1);
}
"""
ASM_LIB = """int lib_tab[3] = {1, 2, 3};
int lib_get(int i) { return lib_tab[i]; }
"""
ASM_EXPECTED = 3 * 100 + 7

GC_MAIN = """int helper(int x) { return x + 1; }
int unused(int x) { int a[8]; a[0] = x; return a[0] * 7 + helper(x); }
int counter = 5;
int last(int x) { return helper(x) * 2 + counter; }
int main() { return last(10) + helper(1); }
"""
GC_EXPECTED = (11 * 2 + 5) + 2


# Separately compiled pdp11 objects, linked with `--link --format=raw` and run on open-simh's
# pdp11 (tests/pdp11_sim.py). Every object format carries the ".." base-shift relocation a
# defined global's address needs and the PC-relative relocations of cross-object references.
class Pdp11LinkTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        BUILD.mkdir(parents=True, exist_ok=True)

    def compile(self, stem, source, fmt):
        source_path = BUILD / f"{stem}.c"
        object_path = BUILD / f"{stem}.{fmt}"
        if object_path.exists():
            object_path.unlink()
        source_path.write_text(source)
        result = subprocess.run(
            [str(RCC), "--target=pdp11", f"--format={fmt}", f"--out={object_path}", str(source_path)],
            capture_output=True, text=True,
        )
        self.assertEqual(result.returncode, 0, result.stderr)
        return object_path

    def link_and_run(self, stem, objects, extra=()):
        output = BUILD / f"{stem}.raw"
        result = subprocess.run(
            [str(RCC), "--link", "--target=pdp11", "--format=raw", f"--out={output}", *extra] + [str(o) for o in objects],
            capture_output=True, text=True,
        )
        self.assertEqual(result.returncode, 0, result.stderr)
        values, text = pdp11_sim.run(output, ["r0"])
        self.assertIsNotNone(values, "the simulator timed out")
        self.assertIn("HALT instruction, PC: 010012 ", text, "the program didn't stop at its final HALT")
        return int(values["r0"], 8)

    def check_format(self, fmt):
        main_obj = self.compile(f"{fmt}_main", MAIN, fmt)
        lib_obj = self.compile(f"{fmt}_lib", LIB, fmt)
        self.assertEqual(self.link_and_run(f"{fmt}_prog", [main_obj, lib_obj]), EXPECTED)
        self.assertEqual(self.link_and_run(f"{fmt}_prog_rev", [lib_obj, main_obj]), EXPECTED)

    def test_coff_globals(self):
        self.check_format("coff")

    def test_aout_globals(self):
        self.check_format("aout")

    def test_elf_globals(self):
        self.check_format("elf")

    def test_pc_relative_external_with_addend(self):
        main_obj = self.compile("asm_main", ASM_MAIN, "coff")
        lib_obj = self.compile("asm_lib", ASM_LIB, "coff")
        self.assertEqual(self.link_and_run("asm_prog", [main_obj, lib_obj]), ASM_EXPECTED)
        self.assertEqual(self.link_and_run("asm_prog_rev", [lib_obj, main_obj]), ASM_EXPECTED)

    def test_gc_sections_keeps_pc_relative_references_right(self):
        obj = self.compile("gc_main", GC_MAIN, "coff")
        full = BUILD / "gc_full.raw"
        self.assertEqual(self.link_and_run("gc_full", [obj]), GC_EXPECTED)
        self.assertEqual(self.link_and_run("gc_prog", [obj], ["--gc-sections"]), GC_EXPECTED)
        self.assertLess((BUILD / "gc_prog.raw").stat().st_size, full.stat().st_size)


if __name__ == "__main__":
    unittest.main()
