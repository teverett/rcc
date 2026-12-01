from pathlib import Path
import subprocess
import sys
import unittest


ROOT = Path(__file__).resolve().parents[1]
RCC = Path(sys.argv.pop(1) if len(sys.argv) > 1 else ROOT / "build/bin/rcc").resolve()
BUILD = ROOT / "build/m16c-link-tests"
SIM = ROOT / "tests/m16c_sim.py"


# Separately compiled M16C objects linked with `--link` and run on tests/m16c_sim.py. Calls
# between objects are JSR.A with a 20-bit address relocation; globals are abs16 operands. A
# linked program must compute exactly what the same source compiled as one file does.
class M16cLinkTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        BUILD.mkdir(parents=True, exist_ok=True)

    def compile(self, stem, source, fmt="coff", target="m16c"):
        source_path = BUILD / f"{stem}.c"
        object_path = BUILD / f"{stem}.{'o' if fmt != 'raw' else 'raw'}"
        source_path.write_text(source)
        result = subprocess.run(
            [str(RCC), f"--target={target}", f"--format={fmt}", f"--out={object_path}", str(source_path)],
            capture_output=True, text=True,
        )
        self.assertEqual(result.returncode, 0, result.stderr)
        return object_path

    def run_image(self, image):
        run = subprocess.run([sys.executable, "-I", str(SIM), str(image)], capture_output=True, text=True)
        self.assertEqual(run.returncode, 0, run.stderr)
        return int(run.stdout.strip())

    def link(self, stem, objects, target="m16c"):
        output = BUILD / f"{stem}.raw"
        return subprocess.run(
            [str(RCC), "--link", f"--target={target}", "--format=raw", f"--out={output}"] + [str(o) for o in objects],
            capture_output=True, text=True,
        ), output

    def link_and_run(self, stem, objects, target="m16c"):
        result, output = self.link(stem, objects, target)
        self.assertEqual(result.returncode, 0, result.stderr)
        return self.run_image(output)

    def link_matches_whole_program(self, stem, main_source, lib_source, whole_source, expected):
        main_obj = self.compile(f"{stem}_main", main_source)
        lib_obj = self.compile(f"{stem}_lib", lib_source)
        self.assertEqual(self.link_and_run(stem, [main_obj, lib_obj]), expected)
        self.assertEqual(self.run_image(self.compile(f"{stem}_whole", whole_source, "raw")), expected)

    def test_cross_object_call_with_parameters(self):
        lib = "int sub(int a, int b) {\n    return a - b;\n}\n"
        main = "int main() {\n    return sub(50, 8);\n}\n"
        self.link_matches_whole_program("param", "int sub(int a, int b);\n" + main, lib, lib + main, 42)

    def test_cross_object_recursion_with_locals(self):
        lib = ("int sum(int n) {\n    int rest;\n    if (n == 0) return 0;\n    rest = sum(n - 1);\n"
               "    return n + rest;\n}\n")
        main = "int main() { return sum(10); }\n"
        self.link_matches_whole_program("rec", "extern int sum(int n);\n" + main, lib, lib + main, 55)

    def test_cross_object_long_return_value(self):
        lib = "long grow(long a) {\n    long b;\n    b = a + 1;\n    return b;\n}\n"
        main = "int main() {\n    long q;\n    q = grow(100000);\n    return q == 100001 && (q >> 16) == 1;\n}\n"
        self.link_matches_whole_program("long_ret", "extern long grow(long a);\n" + main, lib, lib + main, 1)

    def test_cross_object_long_arithmetic_in_both_objects(self):
        lib = "long total;\nvoid add(long v) {\n    total = total + v;\n}\n"
        main = ("int main() {\n    long i;\n    for (i = 0; i < 4; i = i + 1) add(70000);\n"
                "    return total == 280000 && (total >> 16) == 4;\n}\n")
        self.link_matches_whole_program(
            "long_arith", "extern long total;\nextern void add(long v);\n" + main, lib, lib + main, 1
        )

    def test_cross_object_long_long_arguments_and_result(self):
        lib = "long long mix(long long a, int b, long long c) {\n    return a - c + b;\n}\n"
        main = ("int main() {\n    long long r = mix(0x100000000LL, 7, 1);\n"
                "    return r == 0x100000006LL && (int)(r >> 32) == 1;\n}\n")
        self.link_matches_whole_program(
            "ll_args", "long long mix(long long a, int b, long long c);\n" + main, lib, lib + main, 1
        )

    def test_cross_object_int_argument_widened_to_long(self):
        lib = "long neg(long v) {\n    return -v;\n}\n"
        main = "int main() {\n    int i = 300;\n    long r = neg(i);\n    return r == -300L && (int)(r >> 16) == -1;\n}\n"
        self.link_matches_whole_program("widen", "long neg(long v);\n" + main, lib, lib + main, 1)

    def test_cross_object_long_global_through_pointer(self):
        lib = "long counter = 65535;\nlong *where() {\n    return &counter;\n}\n"
        main = ("extern long counter;\nlong *where();\nint main() {\n    long *p = where();\n"
                "    *p = *p + 2;\n    return counter == 65537L;\n}\n")
        main_obj = self.compile("ptr_main", main)
        lib_obj = self.compile("ptr_lib", lib)
        self.assertEqual(self.link_and_run("ptr", [main_obj, lib_obj]), 1)

    # A function address taken in one object (MOVA of the callee's label, relocated) and called
    # through JSRI.A in another.
    def test_cross_object_function_pointer(self):
        lib = "int answer() {\n    return 42;\n}\nint call(int p) {\n    return (p)();\n}\n"
        main = "int answer();\nint call(int p);\nint main() {\n    int fp;\n    fp = &answer;\n    return call(fp);\n}\n"
        main_obj = self.compile("fp_main", main)
        lib_obj = self.compile("fp_lib", lib)
        self.assertEqual(self.link_and_run("fp", [main_obj, lib_obj]), 42)

    def test_cross_object_char_and_array_globals(self):
        lib = "char tag = -5;\nint table[4] = {10, 20, 30, 40};\n"
        main = ("extern char tag;\nextern int table[4];\nint main() {\n    int s = tag;\n    int i;\n"
                "    for (i = 0; i < 4; i++) s = s + table[i];\n    return s;\n}\n")
        main_obj = self.compile("glob_main", main)
        lib_obj = self.compile("glob_lib", lib)
        self.assertEqual(self.link_and_run("glob", [main_obj, lib_obj]), 95)

    def test_three_objects_in_either_order(self):
        a = self.compile("three_a", "int b_fn(int y);\nint a_fn(int x) {\n    return b_fn(x) + 1;\n}\n")
        b = self.compile("three_b", "int b_fn(int x) {\n    return x * 2;\n}\n")
        m = self.compile("three_main", "int a_fn(int y);\nint main() {\n    return a_fn(20) + 1;\n}\n")
        self.assertEqual(self.link_and_run("three1", [m, a, b]), 42)
        self.assertEqual(self.link_and_run("three2", [b, a, m]), 42)

    def test_m30626fjpfp_objects_link_like_m16c(self):
        lib = self.compile("alias_lib", "long twice(long a) {\n    return a + a;\n}\n", target="m30626fjpfp")
        main = self.compile("alias_main", "long twice(long a);\nint main() {\n    return twice(50000) == 100000;\n}\n",
                            target="m30626fjpfp")
        self.assertEqual(self.link_and_run("alias", [main, lib], target="m30626fjpfp"), 1)

    # An asm block's label in one object is reachable by name from another object's asm block
    # (JSR.A, since a relative jump can't reach a symbol in another object).
    def test_cross_object_asm_label(self):
        lib_obj = self.compile(
            "asm_lib",
            "int stash;\nvoid setup() {\n    asm {\n        jmp setup_end\nadd_five:\n        add.w 5,g_stash\n"
            "        rts\nsetup_end:\n    }\n}\n",
        )
        main_obj = self.compile(
            "asm_main",
            "extern int stash;\nextern void setup();\nint main() {\n    stash = 30;\n    setup();\n"
            "    asm {\n        jsr add_five\n        jsr add_five\n    }\n    return stash;\n}\n",
        )
        self.assertEqual(self.link_and_run("asm", [main_obj, lib_obj]), 40)

    def test_relative_jump_to_another_object_is_rejected(self):
        source = "int main() {\n    asm {\n        jsr.w elsewhere\n    }\n    return 0;\n}\n"
        source_path = BUILD / "rel_ext.c"
        source_path.write_text(source)
        result = subprocess.run(
            [str(RCC), "--target=m16c", "--format=coff", f"--out={BUILD / 'rel_ext.o'}", str(source_path)],
            capture_output=True, text=True,
        )
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("isn't defined in this file", result.stderr + result.stdout)

    # A 16-bit address field that no longer fits once the objects are laid out is an error, not
    # a silently truncated address.
    def test_abs16_overflow_is_an_error(self):
        big = self.compile("big_lib", "char pad[65000];\nint late;\n")
        main = self.compile("big_main", "extern int late;\nint main() {\n    late = 1;\n    return late;\n}\n")
        result, _ = self.link("big", [main, big])
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("doesn't fit its field", result.stderr)


if __name__ == "__main__":
    unittest.main()
