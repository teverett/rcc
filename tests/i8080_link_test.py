from pathlib import Path
import subprocess
import sys
import unittest


ROOT = Path(__file__).resolve().parents[1]
RCC = Path(sys.argv.pop(1) if len(sys.argv) > 1 else ROOT / "build/bin/rcc").resolve()
BUILD = ROOT / "build/i8080-link-tests"
SIM = ROOT / "tests/i8080_sim.py"


# Separately compiled 8080 objects linked with `--link` and run on a real 8080 core
# (tests/i8080_sim.py). The linker's synthesized entry object defines every shared memory cell
# the objects defer to it - ac/bc/cx/dx/ptr, the frame pointer `fp`, and the wide (`long`)
# scratch cells - so a linked program must compute exactly what the same source compiled as one
# file does.
class I8080LinkTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        BUILD.mkdir(parents=True, exist_ok=True)

    def compile(self, stem, source, fmt="coff"):
        source_path = BUILD / f"{stem}.c"
        object_path = BUILD / f"{stem}.{'o' if fmt != 'raw' else 'raw'}"
        source_path.write_text(source)
        result = subprocess.run(
            [str(RCC), "--target=8080", f"--format={fmt}", f"--out={object_path}", str(source_path)],
            capture_output=True, text=True,
        )
        self.assertEqual(result.returncode, 0, result.stderr)
        return object_path

    def run_image(self, image):
        run = subprocess.run([sys.executable, "-I", str(SIM), str(image)], capture_output=True, text=True)
        self.assertEqual(run.returncode, 0, run.stderr)
        return int(run.stdout.strip())

    def link_and_run(self, stem, objects):
        output = BUILD / f"{stem}.raw"
        result = subprocess.run(
            [str(RCC), "--link", "--target=8080", "--format=raw", f"--out={output}"] + [str(o) for o in objects],
            capture_output=True, text=True,
        )
        self.assertEqual(result.returncode, 0, result.stderr)
        return self.run_image(output)

    def link_matches_whole_program(self, stem, main_source, lib_source, whole_source, expected):
        main_obj = self.compile(f"{stem}_main", main_source)
        lib_obj = self.compile(f"{stem}_lib", lib_source)
        self.assertEqual(self.link_and_run(stem, [main_obj, lib_obj]), expected)
        self.assertEqual(self.run_image(self.compile(f"{stem}_whole", whole_source, "raw")), expected)

    def test_cross_object_call_with_a_parameter(self):
        main_obj = self.compile("param_main", "int helper(int x);\nint main() {\n    return helper(1);\n}\n")
        lib_obj = self.compile("param_lib", "int helper(int x) {\n    return x + 41;\n}\n")
        self.assertEqual(self.link_and_run("param", [main_obj, lib_obj]), 42)

    def test_cross_object_call_with_a_local_variable(self):
        main_obj = self.compile("local_main", "int helper();\nint main() {\n    return helper();\n}\n")
        lib_obj = self.compile(
            "local_lib", "int helper() {\n    int total;\n    total = 41;\n    total = total + 1;\n    return total;\n}\n"
        )
        self.assertEqual(self.link_and_run("local", [main_obj, lib_obj]), 42)

    def test_cross_object_recursion_with_locals(self):
        main_obj = self.compile("rec_main", "extern int sum(int n);\nint main() { return sum(10); }\n")
        lib_obj = self.compile(
            "rec_lib", "int sum(int n) {\n    int rest;\n    if (n == 0) return 0;\n    rest = sum(n - 1);\n"
            "    return n + rest;\n}\n"
        )
        self.assertEqual(self.link_and_run("rec", [main_obj, lib_obj]), 55)

    # `long` arithmetic goes through the wa*/wb*/wret* scratch cells, which only the linker's entry
    # object defines under separate compilation.
    def test_cross_object_long_return_value(self):
        lib = "long grow(long a) {\n    long b;\n    b = a + 1;\n    return b;\n}\n"
        main = "int main() {\n    long q;\n    q = grow(100000);\n    return q == 100001;\n}\n"
        self.link_matches_whole_program("long_ret", "extern long grow(long a);\n" + main, lib, lib + main, 1)

    def test_cross_object_long_arithmetic_in_both_objects(self):
        lib = "long total;\nvoid add(long v) {\n    total = total + v;\n}\n"
        main = ("int main() {\n    long i;\n    for (i = 0; i < 4; i = i + 1) add(70000);\n"
                "    return total == 280000 && (total >> 16) == 4;\n}\n")
        self.link_matches_whole_program(
            "long_arith", "extern long total;\nextern void add(long v);\n" + main, lib, lib + main, 1
        )

    # A plain (non-`extern`) prototype for a function another object defines carries its signature:
    # the argument is converted to the parameter type and the `long` result read back as a `long`.
    def test_plain_prototype_carries_a_long_signature(self):
        lib = "long twice(long a) {\n    return a + a;\n}\n"
        main = "int main() {\n    long r;\n    r = twice(50000);\n    return r == 100000;\n}\n"
        self.link_matches_whole_program("proto_long", "long twice(long a);\n" + main, lib, lib + main, 1)

    def test_plain_prototype_converts_a_char_argument(self):
        lib = "int low(unsigned char c) {\n    return c;\n}\n"
        main = "int main() {\n    return low(300);\n}\n"
        self.link_matches_whole_program("proto_char", "int low(unsigned char c);\n" + main, lib, lib + main, 44)

    def test_prototype_before_a_same_file_definition(self):
        source = "int later(int x);\nint main() {\n    return later(6);\n}\nint later(int x) {\n    return x * 7;\n}\n"
        main_obj = self.compile("proto_same", source)
        self.assertEqual(self.link_and_run("proto_same", [main_obj]), 42)

    # An asm block's label in one object is reachable by name from another object's asm block.
    def test_cross_object_asm_label(self):
        lib_obj = self.compile(
            "asm_lib",
            "int stash;\nvoid setup() {\n    asm {\n        jmp setup_end\nadd_five:\n        lhld g_stash\n"
            "        lxi d, 5\n        dad d\n        shld g_stash\n        ret\nsetup_end:\n    }\n}\n",
        )
        main_obj = self.compile(
            "asm_main",
            "extern int stash;\nextern void setup();\nint main() {\n    stash = 30;\n    setup();\n"
            "    asm {\n        call add_five\n        call add_five\n    }\n    return stash;\n}\n",
        )
        self.assertEqual(self.link_and_run("asm", [main_obj, lib_obj]), 40)


if __name__ == "__main__":
    unittest.main()
