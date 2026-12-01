from pathlib import Path
import re
import subprocess
import sys
import unittest


ROOT = Path(__file__).resolve().parents[1]
RCC = Path(sys.argv.pop(1) if len(sys.argv) > 1 else ROOT / "build/bin/rcc").resolve()
BUILD = ROOT / "build/i8008-link-tests"


def simulator_source():
    # The same 8008 core tests/run_tests.sh's check_8008() runs: it prints the `ac` cell after the halt loop.
    text = (ROOT / "tests/run_tests.sh").read_text()
    body = text[text.index("check_8008() {"):]
    match = re.search(r"<<'PY'\n(.*?)\nPY\n", body, re.S)
    return match.group(1)


# A symbol's address under separate compilation is split across two byte immediates, relocated as the low and high
# byte of one 16-bit sum: whenever the low-byte addition overflows, the carry must reach the high byte. These link a
# second object whose globals land at every low-byte offset across a page boundary, so some of them always do.
class I8008LinkTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        BUILD.mkdir(parents=True, exist_ok=True)
        cls.sim = BUILD / "sim8008.py"
        cls.sim.write_text(simulator_source())

    def compile(self, stem, source):
        source_path = BUILD / f"{stem}.c"
        object_path = BUILD / f"{stem}.o"
        source_path.write_text(source)
        result = subprocess.run(
            [str(RCC), "--target=8008", "--format=coff", f"--out={object_path}", str(source_path)],
            capture_output=True, text=True,
        )
        self.assertEqual(result.returncode, 0, result.stderr)
        return object_path

    def link_and_run(self, stem, objects):
        output = BUILD / f"{stem}.raw"
        result = subprocess.run(
            [str(RCC), "--link", "--target=8008", "--format=raw", f"--out={output}"] + [str(o) for o in objects],
            capture_output=True, text=True,
        )
        self.assertEqual(result.returncode, 0, result.stderr)
        run = subprocess.run([sys.executable, "-I", str(self.sim), str(output)], capture_output=True, text=True)
        self.assertEqual(run.returncode, 0, run.stderr)
        return run.stdout.strip()

    def test_address_of_global_across_page_boundary(self):
        main_obj = self.compile("addr_main", "extern int *getp(void);\nint main(void) { return *getp(); }\n")
        for pad in range(20, 50):
            lib_obj = self.compile(
                f"addr_lib{pad}",
                f"char pad[{pad}];\nint g = 1234;\nint *getp(void) {{ pad[0] = 0; return &g; }}\n",
            )
            self.assertEqual(self.link_and_run(f"addr{pad}", [main_obj, lib_obj]), "1234", f"pad={pad}")

    def test_global_array_and_local_pointer_table_across_page_boundary(self):
        main_obj = self.compile("table_main", "extern int pick(int i);\nint main(void) { return pick(1); }\n")
        for pad in range(20, 50):
            lib_obj = self.compile(
                f"table_lib{pad}",
                f"char pad[{pad}];\nint a = 5;\nint b = 77;\nint arr[3] = {{1, 2, 3}};\n"
                "int pick(int i) {\n    int *t[2] = {a, b};\n    pad[0] = 0;\n    return *t[i] + arr[i];\n}\n",
            )
            self.assertEqual(self.link_and_run(f"table{pad}", [main_obj, lib_obj]), "79", f"pad={pad}")

    # The linker's own entry sequence has to set up the same software stacks as a whole-program `_start` - the
    # subexpression stack, the frame-pointer chain and the frame allocator - or every Param/Local is garbage.
    def test_cross_object_call_with_a_parameter(self):
        main_obj = self.compile("param_main", "int helper(int x);\nint main(void) { return helper(1); }\n")
        lib_obj = self.compile("param_lib", "int helper(int x) { return x + 41; }\n")
        self.assertEqual(self.link_and_run("param", [main_obj, lib_obj]), "42")

    def test_cross_object_recursion_with_locals(self):
        main_obj = self.compile("local_main", "int sum(int n);\nint main(void) { return sum(5); }\n")
        lib_obj = self.compile(
            "local_lib", "int sum(int n) {\n    int k;\n    k = n;\n    if (n == 0) return 0;\n    return k + sum(n - 1);\n}\n"
        )
        self.assertEqual(self.link_and_run("local", [main_obj, lib_obj]), "15")

    def test_unpaired_high_byte_of_a_relocated_address_is_rejected(self):
        source_path = BUILD / "unpaired.c"
        source_path.write_text("int g;\nint main(void) {\n    asm {\n        mvihi h, g\n        hlt\n    }\n    return 0;\n}\n")
        result = subprocess.run(
            [str(RCC), "--target=8008", "--format=coff", f"--out={BUILD / 'unpaired.o'}", str(source_path)],
            capture_output=True, text=True,
        )
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("line 4: asm { ... }: 'mvihi' of a relocatable address must be followed directly by 'mvilo'",
                      result.stderr + result.stdout)


if __name__ == "__main__":
    unittest.main()
