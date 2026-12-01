from pathlib import Path
import subprocess
import sys
import unittest


ROOT = Path(__file__).resolve().parents[1]
RCC = Path(sys.argv.pop(1) if len(sys.argv) > 1 else ROOT / "build/bin/rcc").resolve()
BUILD = ROOT / "build/mc68328-link-tests"
sys.path.insert(0, str(ROOT / "tests"))

import mc68328_qemu  # noqa: E402


# Separately compiled mc68328 objects linked with `--link --format=raw` (the linker synthesizes the
# reset vector table and entry sequence) and run on qemu-system-m68k -cpu m68000 from the image's
# own reset vectors (tests/mc68328_qemu.py). A linked program must compute exactly what the same
# source compiled as one file does.
class MC68328LinkTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        BUILD.mkdir(parents=True, exist_ok=True)

    def compile(self, stem, source, fmt="coff", expect_ok=True):
        source_path = BUILD / f"{stem}.c"
        object_path = BUILD / f"{stem}.{'o' if fmt != 'raw' else 'raw'}"
        if object_path.exists():
            object_path.unlink()
        source_path.write_text(source)
        result = subprocess.run(
            [str(RCC), "--target=mc68328", f"--format={fmt}", f"--out={object_path}", str(source_path)],
            capture_output=True, text=True,
        )
        if expect_ok:
            self.assertEqual(result.returncode, 0, result.stderr)
        return object_path if expect_ok else result

    def run_image(self, image):
        result = mc68328_qemu.run(image)
        self.assertIsNotNone(result, "qemu never reached the halt loop")
        return result

    def link(self, stem, objects):
        output = BUILD / f"{stem}.raw"
        result = subprocess.run(
            [str(RCC), "--link", "--target=mc68328", "--format=raw", f"--out={output}"] + [str(o) for o in objects],
            capture_output=True, text=True,
        )
        self.assertEqual(result.returncode, 0, result.stderr)
        return output

    def link_matches_whole_program(self, stem, main_source, lib_source, whole_source, expected, fmt="coff"):
        main_obj = self.compile(f"{stem}_main", main_source, fmt)
        lib_obj = self.compile(f"{stem}_lib", lib_source, fmt)
        self.assertEqual(self.run_image(self.link(stem, [main_obj, lib_obj])), expected)
        whole = self.compile(f"{stem}_whole", whole_source, "raw")
        self.assertEqual(self.run_image(whole), expected)

    def test_linked_image_starts_with_reset_vectors(self):
        image = self.link("vectors", [self.compile("vectors_main", "int main() {\n    return 3;\n}\n")])
        data = image.read_bytes()
        self.assertEqual(data[0:4], bytes([0x00, 0x10, 0x00, 0x00]), "vector 0: initial SSP")
        self.assertEqual(data[4:8], bytes([0x00, 0x00, 0x00, 0x08]), "vector 1: initial PC is _start")
        self.assertEqual(data[8:14], bytes([0x2E, 0x7C, 0x00, 0x10, 0x00, 0x00]), "_start: move.l #0x100000,sp")
        self.assertEqual(self.run_image(image), 3)

    def test_cross_object_calls_and_narrow_params(self):
        lib = ("int sub(int a, int b) {\n    return a - b;\n}\n"
               "int fact(int n) {\n    if (n < 2) return 1;\n    return n * fact(n - 1);\n}\n"
               "int narrow(char c, short s, unsigned char u) {\n    return c * 100 + s + u;\n}\n")
        main = ("int main() {\n    return sub(90, 7) * 100000 + fact(7) * 10 + "
                "(narrow(-2, 300, 200) == 300);\n}\n")
        decls = "int sub(int a, int b);\nint fact(int n);\nint narrow(char c, short s, unsigned char u);\n"
        self.link_matches_whole_program("calls", decls + main, lib, lib + main, 83 * 100000 + 5040 * 10 + 1)

    # 32-bit `*` must multiply all 32 bits of both operands, not just their low 16 (the 68000's
    # MULU.W/MULS.W are 16x16->32 only).
    def test_cross_object_long_multiply(self):
        lib = ("long scale(long v, long k) {\n    return v * k;\n}\n"
               "unsigned long uscale(unsigned long v, unsigned long k) {\n    return v * k;\n}\n"
               "long acc;\nvoid accumulate(long v) {\n    acc *= v;\n}\n")
        main = ("int main() {\n    int ok = 0;\n    long a = 100000;\n    acc = 3;\n"
                "    if (a * 3 + 1 == 300001) ok += 1;\n    if (scale(70000, 70000) == 605032704) ok += 2;\n"
                "    if (scale(-123457, 777) == -95926089) ok += 4;\n"
                "    if (uscale(0xFFFFFFFFUL, 0xFFFFFFFFUL) == 1) ok += 8;\n"
                "    accumulate(100000);\n    accumulate(10);\n    if (acc == 3000000) ok += 16;\n    return ok;\n}\n")
        decls = ("long scale(long v, long k);\nunsigned long uscale(unsigned long v, unsigned long k);\n"
                 "extern long acc;\nvoid accumulate(long v);\n")
        self.link_matches_whole_program("long_mul", decls + main, lib, lib + main, 31)

    def test_long_multiply_in_one_object(self):
        source = ("int main() {\n    long x = 65537;\n    long y = -65536;\n    int ok = 0;\n"
                  "    if (x * x == 131073) ok += 1;\n    if (y * 3 == -196608) ok += 2;\n"
                  "    x *= 40000;\n    if (x == -1673487296) ok += 4;\n    return ok;\n}\n")
        self.assertEqual(self.run_image(self.compile("long_mul_one", source, "raw")), 7)

    def test_cross_object_long_divide_and_long_long(self):
        lib = ("long ldiv(long a, long b) {\n    return a / b * 1000 + a % b;\n}\n"
               "long long big(long long v, int k) {\n    return v * k + 1;\n}\n")
        main = ("int main() {\n    int ok = 0;\n    if (ldiv(1000000, 7) == 142857001) ok += 1;\n"
                "    if (big(0x123456789LL, 3) == 0x369d0369cLL) ok += 2;\n    return ok;\n}\n")
        decls = "long ldiv(long a, long b);\nlong long big(long long v, int k);\n"
        self.link_matches_whole_program("ldiv", decls + main, lib, lib + main, 3)

    def test_cross_object_struct_through_pointer_and_struct_array(self):
        struct = "struct R { char tag; long v; short s; };\nstruct C { char a; char b; char c; };\n"
        lib = (struct + "struct R gr;\nvoid initr() {\n    gr.tag = 4;\n    gr.v = 200000;\n    gr.s = -3;\n}\n"
               "void fill(struct C *c, int n) {\n    int i;\n    for (i = 0; i < n; i++) {\n        c->a = i;\n"
               "        c->c = i + 10;\n        c = c + 1;\n    }\n}\n"
               "long rsum(struct R *r) {\n    return r->tag + r->v + r->s;\n}\n")
        main = ("int main() {\n    struct C cs[6];\n    struct C *p;\n    initr();\n    fill(&cs[0], 6);\n"
                "    p = &cs[5];\n    return (rsum(&gr) == 200001) + cs[4].c * 10 + p[-2].a * 1000 + "
                "((char *)&cs[5] - (char *)&cs[0]) * 10000;\n}\n")
        decls = ("extern struct R gr;\nextern void initr();\nextern void fill(struct C *c, int n);\n"
                 "extern long rsum(struct R *r);\n")
        self.link_matches_whole_program("struct", struct + decls + main, lib, lib + main,
                                        1 + 140 + 3000 + 150000)

    # A local array initializer naming a function must store the function's address, so a call
    # through the element reaches the function.
    def test_cross_object_function_pointers_in_local_array(self):
        lib = "int two() {\n    return 2;\n}\nint five() {\n    return 5;\n}\n"
        main = ("int main() {\n    int t[3] = { five, two, five };\n"
                "    return (t[0])() * 100 + (t[1])() * 10 + (t[2])();\n}\n")
        decls = "extern int two();\nextern int five();\n"
        self.link_matches_whole_program("fn_local", decls + main, lib, lib + main, 525)

    def test_function_pointers_in_local_array_of_one_object(self):
        source = ("int sq(int x) {\n    return x * x;\n}\nint inc() {\n    return 41;\n}\n"
                  "int main() {\n    int fns[2] = { inc, inc };\n    int fp;\n    fp = &inc;\n"
                  "    return (fns[1])() + (fns[0])() * 1000 + (fp)() * 100 + sq(3);\n}\n")
        self.assertEqual(self.run_image(self.compile("fn_one", source, "raw")), 41 + 41000 + 4100 + 9)

    def test_cross_object_function_pointer_table_and_variable(self):
        lib = ("int f() {\n    return 6;\n}\nint g() {\n    return 8;\n}\n"
               "int table[2] = { f, g };\nint callit(int p) {\n    return (p)();\n}\n")
        main = ("int main() {\n    int fp;\n    fp = &g;\n    return callit(fp) * 100 + (table[0])() * 10 + "
                "(table[1])();\n}\n")
        decls = "extern int f();\nextern int g();\nextern int table[2];\nextern int callit(int p);\n"
        self.link_matches_whole_program("fn_table", decls + main, lib, lib + main, 868)

    def test_asm_blocks_across_objects(self):
        def source(name, value):
            return (f"int {name}_r;\nint {name}() {{\n    asm {{\n        bra.s Lover\n    Lval:\n"
                    f"        dc.w {value}\n    Lover:\n        move.w Lval(pc),d0\n        lea Lval,a2\n"
                    f"        add.w (a2),d0\n        ext.l d0\n        move.l d0,g_{name}_r\n    }}\n"
                    f"    return {name}_r;\n}}\n")
        lib_obj = self.compile("asm_lib", source("libval", 9) + "int shared = 2000;\n")
        main_obj = self.compile(
            "asm_main",
            source("mainval", 4) + "extern int libval();\nint main() {\n    int r;\n    asm {\n"
            "        jsr fn_libval\n        add.l g_shared,d0\n        move.l d0,g_mainval_r\n    }\n"
            "    r = mainval_r;\n    return r * 100 + mainval();\n}\n",
        )
        self.assertEqual(self.run_image(self.link("asm", [main_obj, lib_obj])), 2018 * 100 + 8)
        self.assertEqual(self.run_image(self.link("asm_rev", [lib_obj, main_obj])), 2018 * 100 + 8)

    def test_elf_and_aout_objects_link(self):
        lib = "long scale(long v) {\n    return v * 100000;\n}\n"
        main = "long scale(long v);\nint main() {\n    return scale(7) == 700000;\n}\n"
        for fmt in ("elf", "aout"):
            with self.subTest(fmt=fmt):
                main_obj = self.compile(f"fmt_{fmt}_main", main, fmt)
                lib_obj = self.compile(f"fmt_{fmt}_lib", lib, fmt)
                self.assertEqual(self.run_image(self.link(f"fmt_{fmt}", [main_obj, lib_obj])), 1)

    def test_68000_object_is_rejected(self):
        obj = BUILD / "foreign.o"
        source = BUILD / "foreign.c"
        source.write_text("int main() {\n    return 0;\n}\n")
        subprocess.run([str(RCC), "--target=68000", "--format=coff", f"--out={obj}", str(source)], check=True)
        result = subprocess.run([str(RCC), "--link", "--target=mc68328", "--format=raw",
                                 f"--out={BUILD / 'foreign.raw'}", str(obj)], capture_output=True, text=True)
        self.assertNotEqual(result.returncode, 0)

    def test_branch_to_another_object_is_rejected(self):
        result = self.compile("rel_bra", "int main() {\n    asm {\n        bsr elsewhere\n    }\n    return 0;\n}\n",
                              expect_ok=False)
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("line 3: asm { ... }: branch to external symbol 'elsewhere'", result.stderr)
        self.assertFalse((BUILD / "rel_bra.o").exists())

    def test_undefined_symbol_fails_at_link_time(self):
        main_obj = self.compile("undef_main", "extern int absent();\nint main() {\n    return absent();\n}\n")
        result = subprocess.run([str(RCC), "--link", "--target=mc68328", "--format=raw",
                                 f"--out={BUILD / 'undef.raw'}", str(main_obj)], capture_output=True, text=True)
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("undefined symbol 'fn_absent'", result.stderr)


if __name__ == "__main__":
    unittest.main(verbosity=2)
