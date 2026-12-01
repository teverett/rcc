from pathlib import Path
import subprocess
import sys
import unittest


ROOT = Path(__file__).resolve().parents[1]
RCC = Path(sys.argv.pop(1) if len(sys.argv) > 1 else ROOT / "build/bin/rcc").resolve()
BUILD = ROOT / "build/pdp10-link-tests"
sys.path.insert(0, str(ROOT / "tests"))

import pdp10_rim10  # noqa: E402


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


# Separately compiled pdp10 objects, linked with `--link --format=raw` and run on open-simh's
# pdp10 (tests/pdp10_rim10.py). Every object format must carry the ".." base-shift relocations
# a defined global needs, so programs with globals link the same way from coff, aout and elf.
class Pdp10LinkTest(unittest.TestCase):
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
            [str(RCC), "--target=pdp10", f"--format={fmt}", f"--out={object_path}", str(source_path)],
            capture_output=True, text=True,
        )
        self.assertEqual(result.returncode, 0, result.stderr)
        return object_path

    def link_and_run(self, stem, objects, extra=()):
        output = BUILD / f"{stem}.raw"
        result = subprocess.run(
            [str(RCC), "--link", "--target=pdp10", "--format=raw", f"--out={output}", *extra] + [str(o) for o in objects],
            capture_output=True, text=True,
        )
        self.assertEqual(result.returncode, 0, result.stderr)
        values = pdp10_rim10.run(output, ["AC1"])
        self.assertIsNotNone(values, "the simulator timed out")
        return values["AC1"]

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

    def test_gc_sections_drops_unused_function(self):
        main_obj = self.compile("gc_main", MAIN, "coff")
        lib_obj = self.compile("gc_lib", LIB + "int unused_helper(int x) {\n    return x + factor + lib_total;\n}\n", "coff")
        self.assertEqual(self.link_and_run("gc_prog", [main_obj, lib_obj], ["--gc-sections"]), EXPECTED)
        full = BUILD / "gc_prog_full.raw"
        self.assertEqual(self.link_and_run("gc_prog_full", [main_obj, lib_obj]), EXPECTED)
        self.assertLess((BUILD / "gc_prog.raw").stat().st_size, full.stat().st_size)

    def test_external_array_element(self):
        main_obj = self.compile("arr_main", "extern int shared[3];\nint main() {\n    shared[1] = shared[2] + 5;\n    return shared[1] * 10 + shared[0];\n}\n", "coff")
        lib_obj = self.compile("arr_lib", "int shared[3] = {4, 0, 7};\n", "coff")
        self.assertEqual(self.link_and_run("arr_prog", [main_obj, lib_obj]), 124)

    def test_whole_program_matches(self):
        whole = self.compile("whole", MAIN.replace("extern int lib_total;\nint lib_scale(int x);\n", "") + LIB, "raw")
        values = pdp10_rim10.run(whole, ["AC1"])
        self.assertEqual(values["AC1"], EXPECTED)


if __name__ == "__main__":
    unittest.main()
