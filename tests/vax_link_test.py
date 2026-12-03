from pathlib import Path
import subprocess
import sys
import unittest


ROOT = Path(__file__).resolve().parents[1]
RCC = Path(sys.argv.pop(1) if len(sys.argv) > 1 else ROOT / "build/bin/rcc").resolve()
BUILD = ROOT / "build/vax-link-tests"
sys.path.insert(0, str(ROOT / "tests"))

import vax_sim  # noqa: E402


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

# PC-relative operands naming another object's symbol plus a constant (`g_lib_tab+4`), read,
# written and taken as an address (`moval`), and a `jsb` into the other object.
ASM_MAIN = """extern int lib_tab[3];
int lib_get(int i);
int got;
int addr_ok;
int main() {
    asm {
        movl g_lib_tab+4,r1
        movl r1,g_got
        movl #7,g_lib_tab+8
        moval g_lib_tab+8,r2
        cmpl r2,#g_lib_tab+8
        bneq differ
        movl #1,g_addr_ok
    differ:
        jsb g_lib_bump
    }
    return got * 100 + lib_get(2) + addr_ok * 1000;
}
"""
ASM_LIB = """int lib_tab[3] = {1, 2, 3};
int lib_get(int i) { return lib_tab[i]; }
int lib_bump_dummy;
void lib_bump_holder() {
    asm {
    g_lib_bump:
        incl g_lib_tab+8
        rsb
    }
}
"""
ASM_EXPECTED = 2 * 100 + 8 + 1000

# The object that defines an uninitialized global holds no main(): it still starts out zero, and
# both objects see the same storage.
BSS_MAIN = """extern int lib_count;
extern int lib_arr[4];
int lib_add(int x);
int main() {
    int before = lib_count + lib_arr[0] + lib_arr[3];
    lib_add(5);
    lib_add(6);
    lib_arr[3] = 9;
    return before * 1000 + lib_count * 10 + lib_arr[3];
}
"""
BSS_LIB = """int lib_count;
int lib_arr[4];
int lib_add(int x) { lib_count = lib_count + x; return lib_count; }
"""
BSS_EXPECTED = 11 * 10 + 9

GC_MAIN = """int helper(int x) { return x + 1; }
int unused(int x) { int a[8]; a[0] = x; return a[0] * 7 + helper(x); }
int counter = 5;
int last(int x) { return helper(x) * 2 + counter; }
int main() { return last(10) + helper(1); }
"""
GC_EXPECTED = (11 * 2 + 5) + 2


# Separately compiled vax objects, linked with `--link --format=raw` and run on open-simh's
# vax780 (tests/vax_sim.py). Every object format carries the ".." base-shift relocation a defined
# global's address needs, and the PC-relative relocations of symbolic relative operands.
class VaxLinkTest(unittest.TestCase):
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
            [str(RCC), "--target=vax-KA780", f"--format={fmt}", f"--out={object_path}", str(source_path)],
            capture_output=True, text=True,
        )
        self.assertEqual(result.returncode, 0, result.stderr)
        return object_path

    def link_and_run(self, stem, objects, extra=()):
        output = BUILD / f"{stem}.raw"
        result = subprocess.run(
            [str(RCC), "--link", "--target=vax-KA780", "--format=raw", f"--out={output}", *extra] + [str(o) for o in objects],
            capture_output=True, text=True,
        )
        self.assertEqual(result.returncode, 0, result.stderr)
        values, text = vax_sim.run(output, ["r0"])
        self.assertIsNotNone(values, "the simulator timed out")
        self.assertIn("HALT instruction, PC: 0000400F ", text, "the program didn't stop at its final HALT")
        return int(values["r0"], 16)

    def check_pair(self, stem, main_src, lib_src, fmt, expected):
        main_obj = self.compile(f"{stem}_{fmt}_main", main_src, fmt)
        lib_obj = self.compile(f"{stem}_{fmt}_lib", lib_src, fmt)
        self.assertEqual(self.link_and_run(f"{stem}_{fmt}", [main_obj, lib_obj]), expected)
        self.assertEqual(self.link_and_run(f"{stem}_{fmt}_rev", [lib_obj, main_obj]), expected)

    def test_coff_globals(self):
        self.check_pair("globals", MAIN, LIB, "coff", EXPECTED)

    def test_aout_globals(self):
        self.check_pair("globals", MAIN, LIB, "aout", EXPECTED)

    def test_elf_globals(self):
        self.check_pair("globals", MAIN, LIB, "elf", EXPECTED)

    def test_pc_relative_external_with_addend(self):
        self.check_pair("asm", ASM_MAIN, ASM_LIB, "coff", ASM_EXPECTED)
        self.check_pair("asm", ASM_MAIN, ASM_LIB, "elf", ASM_EXPECTED)

    def test_uninitialized_globals_in_an_object_without_main(self):
        self.check_pair("bss", BSS_MAIN, BSS_LIB, "coff", BSS_EXPECTED)
        self.check_pair("bss", BSS_MAIN, BSS_LIB, "aout", BSS_EXPECTED)

    def test_gc_sections_keeps_references_right(self):
        obj = self.compile("gc_main", GC_MAIN, "coff")
        full = BUILD / "gc_full.raw"
        self.assertEqual(self.link_and_run("gc_full", [obj]), GC_EXPECTED)
        self.assertEqual(self.link_and_run("gc_prog", [obj], ["--gc-sections"]), GC_EXPECTED)
        self.assertLessEqual((BUILD / "gc_prog.raw").stat().st_size, full.stat().st_size)


if __name__ == "__main__":
    unittest.main()
