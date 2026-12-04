from pathlib import Path
import subprocess
import sys
import unittest


ROOT = Path(__file__).resolve().parents[1]
RCC = Path(sys.argv.pop(1) if len(sys.argv) > 1 else ROOT / "build/bin/rcc").resolve()
BUILD = ROOT / "build/m68k-link-tests"
sys.path.insert(0, str(ROOT / "tests"))

import m68k_qemu  # noqa: E402


# Separately compiled 68000 objects linked with `--link --format=raw` and run on
# qemu-system-m68k -cpu m68000 (tests/m68k_qemu.py). Every absolute reference - a call, a
# global, a function or string address, a `dc.l` - is an abs32 relocation; a linked program must
# compute exactly what the same source compiled as one file does.
class M68kLinkTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        BUILD.mkdir(parents=True, exist_ok=True)

    def compile(self, stem, source, fmt="coff", expect_ok=True):
        source_path = BUILD / f"{stem}.c"
        object_path = BUILD / f"{stem}.{'o' if fmt != 'raw' else 'raw'}"
        source_path.write_text(source)
        result = subprocess.run(
            [str(RCC), "--target=68000", f"--format={fmt}", f"--out={object_path}", str(source_path)],
            capture_output=True, text=True,
        )
        if expect_ok:
            self.assertEqual(result.returncode, 0, result.stderr)
        return object_path if expect_ok else result

    def run_image(self, image):
        result = m68k_qemu.run(image)
        self.assertIsNotNone(result, "qemu never reached the halt loop")
        return result

    def link(self, stem, objects):
        output = BUILD / f"{stem}.raw"
        result = subprocess.run(
            [str(RCC), "--link", "--target=68000", "--format=raw", f"--out={output}"] + [str(o) for o in objects],
            capture_output=True, text=True,
        )
        self.assertEqual(result.returncode, 0, result.stderr)
        return output

    def link_and_run(self, stem, objects):
        return self.run_image(self.link(stem, objects))

    def link_matches_whole_program(self, stem, main_source, lib_source, whole_source, expected, fmt="coff"):
        main_obj = self.compile(f"{stem}_main", main_source, fmt)
        lib_obj = self.compile(f"{stem}_lib", lib_source, fmt)
        self.assertEqual(self.link_and_run(stem, [main_obj, lib_obj]), expected)
        whole = self.compile(f"{stem}_whole", whole_source, "raw")
        self.assertEqual(self.run_image(whole), expected)

    def test_linked_image_starts_with_reset_vectors(self):
        image = self.link("vectors", [self.compile("vectors_main", "int main() {\n    return 3;\n}\n")])
        data = image.read_bytes()
        self.assertEqual(data[0:4], bytes([0x00, 0x10, 0x00, 0x00]), "vector 0: initial SSP")
        self.assertEqual(data[4:8], bytes([0x00, 0x00, 0x00, 0x08]), "vector 1: initial PC is _start")
        self.assertEqual(data[8:14], bytes([0x2E, 0x7C, 0x00, 0x10, 0x00, 0x00]), "_start: move.l #0x100000,sp")
        self.assertEqual(self.run_image(image), 3)

    def test_whole_program_image_starts_with_reset_vectors(self):
        image = self.compile("vectors_whole", "int main() {\n    return 3;\n}\n", "raw")
        data = image.read_bytes()
        self.assertEqual(data[0:4], bytes([0x00, 0x10, 0x00, 0x00]), "vector 0: initial SSP")
        self.assertEqual(data[4:8], bytes([0x00, 0x00, 0x00, 0x08]), "vector 1: initial PC is _start")
        self.assertEqual(data[8:14], bytes([0x2E, 0x7C, 0x00, 0x10, 0x00, 0x00]), "_start: move.l #0x100000,sp")
        self.assertEqual(self.run_image(image), 3)

    def test_cross_object_calls_recursion_and_char_short_params(self):
        lib = ("int sub(int a, int b) {\n    return a - b;\n}\n"
               "int sum(int n) {\n    int rest;\n    if (n == 0) return 0;\n    rest = sum(n - 1);\n"
               "    return n + rest;\n}\n"
               "int narrow(char c, short s, unsigned char u) {\n    return c * 1000 + s + u;\n}\n")
        main = ("int main() {\n    return sub(50, 8) * 10000 + sum(10) * 100 + "
                "(narrow(-3, 1234, 250) == -3000 + 1234 + 250);\n}\n")
        decls = "int sub(int a, int b);\nextern int sum(int n);\nint narrow(char c, short s, unsigned char u);\n"
        self.link_matches_whole_program("calls", decls + main, lib, lib + main, 42 * 10000 + 55 * 100 + 1)

    # 32-bit `*` needs more than one 16-bit MULU.W partial product once either operand exceeds 16
    # bits; `/`/`%` need a full 32-bit divisor.
    def test_cross_object_long_multiply_divide_and_shifts(self):
        lib = ("long total;\nvoid add(long v) {\n    total = total + v;\n}\n"
               "long grow(long a) {\n    return a * 3 + 1;\n}\n"
               "long mix(long a, long b) {\n    return a * b;\n}\n"
               "long ldiv(long a, long b) {\n    return a / b + a % b;\n}\n"
               "unsigned long umix(unsigned long a, unsigned long b) {\n    return (a >> 3) ^ (b << 5);\n}\n")
        main = ("int main() {\n    long i;\n    int ok = 0;\n    for (i = 0; i < 4; i = i + 1) add(70000);\n"
                "    if (total == 280000) ok += 1;\n    if (grow(100000) == 300001) ok += 2;\n"
                "    if (mix(-123456, 789) == -97406784) ok += 4;\n    if (mix(65537, 65537) == 131073) ok += 8;\n"
                "    if (ldiv(1000000, 7) == 142858) ok += 16;\n    if (ldiv(-1000000, 70000) == -14 - 20000) ok += 32;\n"
                "    if (umix(0x12345678UL, 0x01020304UL) == ((0x12345678UL >> 3) ^ (0x01020304UL << 5))) ok += 64;\n"
                "    return ok;\n}\n")
        decls = ("extern long total;\nextern void add(long v);\nextern long grow(long a);\n"
                 "long mix(long a, long b);\nlong ldiv(long a, long b);\n"
                 "unsigned long umix(unsigned long a, unsigned long b);\n")
        self.link_matches_whole_program("long_arith", decls + main, lib, lib + main, 127)

    def test_cross_object_long_long_arguments_and_returns(self):
        lib = ("long long big(long long v, int k) {\n    return v * k + 1;\n}\n"
               "long long lneg(long long v) {\n    return -v;\n}\n"
               "int lcmp(long long a, long long b) {\n    return (a < b) + 2 * (a > b) + 4 * (a == b);\n}\n")
        main = ("int main() {\n    int ok = 0;\n    long long x = 0x123456789LL;\n"
                "    if (big(x, 3) == 0x369d0369cLL) ok += 1;\n    if (lneg(x) == -0x123456789LL) ok += 2;\n"
                "    if (lcmp(-5LL, 0x100000000LL) == 1 && lcmp(x, x) == 4) ok += 4;\n    return ok;\n}\n")
        decls = "long long big(long long v, int k);\nlong long lneg(long long v);\nint lcmp(long long a, long long b);\n"
        self.link_matches_whole_program("longlong", decls + main, lib, lib + main, 7)

    def test_cross_object_struct_through_pointer_and_struct_array(self):
        struct = "struct P { int x; long y; char c; };\nstruct T { char a; char b; char c; };\n"
        lib = (struct + "struct P gp;\nvoid initp() {\n    gp.x = 3;\n    gp.y = 70000;\n    gp.c = 5;\n}\n"
               "void initt(struct T *t, int n) {\n    int i;\n    for (i = 0; i < n; i++) {\n        t->a = i;\n"
               "        t->c = i * 2;\n        t = t + 1;\n    }\n}\n"
               "int sum(struct P *p) {\n    return p->x + (int)(p->y >> 16) + p->c;\n}\n")
        main = ("int main() {\n    struct P q;\n    struct T tarr[5];\n    initp();\n    initt(&tarr[0], 5);\n"
                "    q.x = 10;\n    q.y = 0x30000;\n    q.c = 2;\n    return sum(&gp) + sum(&q) * 100 + "
                "tarr[4].c * 10000 + tarr[3].a * 100000 + ((char *)&tarr[3] - (char *)&tarr[0]) * 1000000;\n}\n")
        decls = ("extern struct P gp;\nextern void initp();\nextern void initt(struct T *t, int n);\n"
                 "extern int sum(struct P *p);\n")
        self.link_matches_whole_program("struct", struct + decls + main, lib, lib + main,
                                        9 + 1500 + 80000 + 300000 + 9000000)

    # Function addresses taken in one object for functions in another: a plain variable, a global
    # table initializer and a local array initializer (each element an immediate address).
    def test_cross_object_function_pointers(self):
        lib = ("int f() {\n    return 42;\n}\nint g() {\n    return 7;\n}\n"
               "int table[2] = { f, g };\nint callit(int p) {\n    return (p)();\n}\n")
        main = ("int main() {\n    int fp;\n    int loc[2] = { g, f };\n    fp = &f;\n"
                "    return callit(fp) * 10000 + (table[1])() * 100 + (loc[0])() + (loc[1])() * 1000;\n}\n")
        decls = "extern int f();\nextern int g();\nextern int table[2];\nextern int callit(int p);\n"
        self.link_matches_whole_program("fnptr", decls + main, lib, lib + main, 420000 + 700 + 7 + 42000)

    def test_string_literals_and_same_named_statics_in_both_objects(self):
        lib = "static int x = 5;\nint getx() {\n    char *s = \"hi\";\n    return x + s[1];\n}\n"
        main = ("static int x = 7;\nextern int getx();\nint main() {\n    char *t = \"AB\";\n"
                "    return getx() * 10 + x + t[0];\n}\n")
        lib_obj = self.compile("str_lib", lib)
        main_obj = self.compile("str_main", main)
        expected = (5 + 105) * 10 + 7 + 65
        self.assertEqual(self.link_and_run("str", [main_obj, lib_obj]), expected)
        self.assertEqual(self.link_and_run("str_rev", [lib_obj, main_obj]), expected)

    # Each object's asm block defines the same local label and reads data through it
    # pc-relatively and by absolute address; one object's asm calls the other's C function and
    # reads its global by name.
    def test_asm_blocks_across_objects(self):
        def source(name, value):
            return (f"int {name}_r;\nint {name}() {{\n    asm {{\n        bra.s Lskip\n    Ldata:\n"
                    f"        dc.w {value}\n    Lskip:\n        move.w Ldata(pc),d0\n        lea Ldata,a1\n"
                    f"        add.w (a1),d0\n        ext.l d0\n        move.l d0,g_{name}_r\n    }}\n"
                    f"    return {name}_r;\n}}\n")
        lib_obj = self.compile("asm_lib", source("libval", 7) + "int shared = 1000;\n")
        main_obj = self.compile(
            "asm_main",
            source("mainval", 5) + "extern int libval();\nint main() {\n    int r;\n    asm {\n"
            "        jsr fn_libval\n        add.l g_shared,d0\n        move.l d0,g_mainval_r\n    }\n"
            "    r = mainval_r;\n    return r * 100 + mainval();\n}\n",
        )
        self.assertEqual(self.link_and_run("asm", [main_obj, lib_obj]), 1014 * 100 + 10)
        self.assertEqual(self.link_and_run("asm_rev", [lib_obj, main_obj]), 1014 * 100 + 10)

    def test_elf_and_aout_objects_link(self):
        lib = "long scale(long v) {\n    return v * 100000;\n}\n"
        main = "long scale(long v);\nint main() {\n    return scale(3) == 300000;\n}\n"
        for fmt in ("elf", "aout"):
            with self.subTest(fmt=fmt):
                main_obj = self.compile(f"fmt_{fmt}_main", main, fmt)
                lib_obj = self.compile(f"fmt_{fmt}_lib", lib, fmt)
                self.assertEqual(self.link_and_run(f"fmt_{fmt}", [main_obj, lib_obj]), 1)

    def test_branch_or_pc_relative_reference_to_another_object_is_rejected(self):
        for stem, line, needle in (("rel_bra", "bra elsewhere", "branch to external symbol 'elsewhere'"),
                                   ("rel_pc", "lea elsewhere(pc),a0", "pc-relative reference to external symbol 'elsewhere'")):
            with self.subTest(stem=stem):
                result = self.compile(stem, f"int main() {{\n    asm {{\n        {line}\n    }}\n    return 0;\n}}\n",
                                      expect_ok=False)
                self.assertNotEqual(result.returncode, 0)
                self.assertIn(f"line 3: asm {{ ... }}: {needle}", result.stderr)
                self.assertFalse((BUILD / f"{stem}.o").exists())

    def test_undefined_symbol_fails_at_link_time(self):
        main_obj = self.compile("undef_main", "extern int nothere();\nint main() {\n    return nothere();\n}\n")
        output = BUILD / "undef.raw"
        result = subprocess.run([str(RCC), "--link", "--target=68000", "--format=raw", f"--out={output}", str(main_obj)],
                                capture_output=True, text=True)
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("undefined symbol 'fn_nothere'", result.stderr)


if __name__ == "__main__":
    unittest.main(verbosity=2)
