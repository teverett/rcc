from pathlib import Path
import subprocess
import sys
import unittest


ROOT = Path(__file__).resolve().parents[1]
RCC = Path(sys.argv.pop(1) if len(sys.argv) > 1 else ROOT / "build/bin/rcc").resolve()
BUILD = ROOT / "build/mcs51-link-tests"
sys.path.insert(0, str(ROOT / "tests"))

import mcs51_sim  # noqa: E402

# Every RAM byte starts as this before a run, so a global whose initializer never ran reads back
# as garbage instead of a lucky zero.
FILL = 0xA5


# Separately compiled 8051 objects linked with `--link` and run on ucsim's real 8051 simulator
# (`s51`, tests/mcs51_sim.py). A linked program must compute exactly what the same source
# compiled as one file does. Covers the 16-bit multiply/divide software loops, function pointers
# in local and global arrays and in struct fields, structs through pointers, char globals, and the
# per-object global initializers the linker's entry object calls.
@unittest.skipUnless(mcs51_sim.available(), "s51 (ucsim, part of sdcc) not installed")
class MCS51LinkTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        BUILD.mkdir(parents=True, exist_ok=True)

    def compile(self, stem, source, fmt="coff", target="8051", expect_ok=True):
        source_path = BUILD / f"{stem}.c"
        object_path = BUILD / f"{stem}.{'o' if fmt != 'raw' else 'raw'}"
        source_path.write_text(source)
        result = subprocess.run(
            [str(RCC), f"--target={target}", f"--format={fmt}", f"--out={object_path}", str(source_path)],
            capture_output=True, text=True,
        )
        if expect_ok:
            self.assertEqual(result.returncode, 0, result.stderr)
        return object_path if expect_ok else result

    def run_image(self, image, cpu="8051"):
        result = mcs51_sim.run(Path(image).read_bytes(), cpu, fill=FILL)
        self.assertIsNotNone(result, "simulator never reached the halt loop")
        return result

    def link(self, stem, objects, extra=()):
        output = BUILD / f"{stem}.raw"
        return subprocess.run(
            [str(RCC), "--link", "--target=8051", "--format=raw", f"--out={output}", *extra] + [str(o) for o in objects],
            capture_output=True, text=True,
        ), output

    def link_and_run(self, stem, objects, cpu="8051", extra=()):
        result, output = self.link(stem, objects, extra)
        self.assertEqual(result.returncode, 0, result.stderr)
        return self.run_image(output, cpu)

    def link_matches_whole_program(self, stem, main_source, lib_source, whole_source, expected, cpu="8051"):
        main_obj = self.compile(f"{stem}_main", main_source)
        lib_obj = self.compile(f"{stem}_lib", lib_source)
        self.assertEqual(self.link_and_run(stem, [main_obj, lib_obj], cpu), expected)
        whole = self.compile(f"{stem}_whole", whole_source, "raw")
        self.assertEqual(self.run_image(whole, cpu), expected)

    def test_globals_defined_outside_mains_object_are_initialized(self):
        lib = ("int counter = 42;\nchar tag = -5;\nunsigned char ub = 200;\nint table[3] = {5, 6, 7};\n"
               "int get() {\n    return counter + tag + ub + table[2];\n}\n")
        main = "int base = 1000;\nint main() {\n    return base + get();\n}\n"
        self.link_matches_whole_program("init", "extern int get();\n" + main, lib, lib + main, 1000 + 42 - 5 + 200 + 7)

    def test_initializers_of_three_objects_all_run_with_gc_sections(self):
        a = self.compile("gc_a", "int av = 11;\nint geta() {\n    return av;\n}\nint unused_a() {\n    return 9;\n}\n")
        b = self.compile("gc_b", "int bv = 22;\nint getb() {\n    return bv;\n}\n")
        main = self.compile("gc_main", "int mv = 33;\nint geta();\nint getb();\n"
                            "int main() {\n    return geta() * 100 + getb() + mv;\n}\n")
        self.assertEqual(self.link_and_run("gc", [main, a, b]), 1155)
        self.assertEqual(self.link_and_run("gc_sections", [main, a, b], extra=("--gc-sections",)), 1155)

    def test_cross_object_signed_and_unsigned_multiply_divide(self):
        lib = ("int smul(int a, int b) {\n    return a * b;\n}\nint sdiv(int a, int b) {\n    return a / b;\n}\n"
               "int smod(int a, int b) {\n    return a % b;\n}\n"
               "unsigned udiv(unsigned a, unsigned b) {\n    return a / b;\n}\n"
               "unsigned umod(unsigned a, unsigned b) {\n    return a % b;\n}\n"
               "unsigned nmul(unsigned char a, unsigned char b) {\n    return a * b;\n}\n")
        main = ("int main() {\n    int ok = 0;\n"
                "    if (smul(-7, 300) == -2100 && smul(-123, -45) == 5535 && smul(181, 181) == 32761) ok += 1;\n"
                "    if (sdiv(-700, 7) == -100 && sdiv(700, -9) == -77 && sdiv(-32767, -1) == 32767) ok += 2;\n"
                "    if (smod(-700, 9) == -7 && smod(700, -9) == 7 && smod(-6, 3) == 0) ok += 4;\n"
                "    if (udiv(65535u, 3u) == 21845u && udiv(60000u, 59999u) == 1u && udiv(40000u, 1u) == 40000u) ok += 8;\n"
                "    if (umod(65535u, 256u) == 255u && umod(50000u, 49999u) == 1u) ok += 16;\n"
                "    if (nmul(200, 200) == 40000u && nmul(255, 255) == 65025u) ok += 32;\n"
                "    return ok;\n}\n")
        decls = ("int smul(int a, int b);\nint sdiv(int a, int b);\nint smod(int a, int b);\n"
                 "unsigned udiv(unsigned a, unsigned b);\nunsigned umod(unsigned a, unsigned b);\n"
                 "unsigned nmul(unsigned char a, unsigned char b);\n")
        self.link_matches_whole_program("muldiv", decls + main, lib, lib + main, 63)

    def test_compound_division_keeps_the_operands_signedness(self):
        lib = ("int sdivby(int x, int y) {\n    x /= y;\n    return x;\n}\n"
               "int smodby(int x, int y) {\n    x %= y;\n    return x;\n}\n"
               "unsigned udivby(unsigned x, unsigned y) {\n    x /= y;\n    return x;\n}\n"
               "int cdiv() {\n    signed char c = -100;\n    unsigned char u = 200;\n    c /= 7;\n    u /= 3;\n"
               "    return c * 1000 + u;\n}\n")
        main = ("int main() {\n    int ok = 0;\n    if (sdivby(-6, 2) == -3 && sdivby(7, -2) == -3) ok += 1;\n"
                "    if (smodby(-7, 2) == -1 && smodby(7, -3) == 1) ok += 2;\n"
                "    if (udivby(65530u, 2u) == 32765u) ok += 4;\n    if (cdiv() == -14000 + 66) ok += 8;\n"
                "    return ok;\n}\n")
        decls = ("int sdivby(int x, int y);\nint smodby(int x, int y);\nunsigned udivby(unsigned x, unsigned y);\n"
                 "int cdiv();\n")
        self.link_matches_whole_program("cdiv", decls + main, lib, lib + main, 15)

    # Function pointers are plain 16-bit CODE addresses: stored in a local array, a global table and
    # struct fields, passed across objects, and called through the pushed-return-address sequence.
    def test_cross_object_function_pointers_in_arrays_and_structs(self):
        lib = ("int f() {\n    return 42;\n}\nint g() {\n    return 7;\n}\n"
               "int table[2] = { f, g };\nint callit(int p) {\n    return (p)();\n}\n"
               "int fromtable(int i) {\n    return (table[i])();\n}\n")
        main = ("struct ops { int k; int fn; char c; int fn2; };\n"
                "int main() {\n    int fp;\n    int loc[3] = { g, f, g };\n    struct ops o;\n    struct ops arr[2];\n"
                "    fp = &f;\n    o.k = 5;\n    o.fn = &g;\n    o.c = 2;\n    o.fn2 = &f;\n    arr[1].fn = &f;\n"
                "    return callit(fp) * 100 + fromtable(1) * 10 + (loc[0])() + (loc[1])() + (loc[2])()\n"
                "        + (o.fn)() + (o.fn2)() + (arr[1].fn)() + o.k + o.c;\n}\n")
        decls = "extern int f();\nextern int g();\nextern int callit(int p);\nextern int fromtable(int i);\n"
        self.link_matches_whole_program("fnptr", decls + main, lib, lib + main,
                                        4200 + 70 + 7 + 42 + 7 + 7 + 42 + 42 + 5 + 2)

    # The library lands at a different base each time, so every hand-built return address and
    # relocated function address moves with it.
    def test_function_pointer_call_at_every_object_base(self):
        lib = self.compile("fpb_lib", "int answer() {\n    return 42;\n}\nint callit(int p) {\n    return (p)();\n}\n")
        for pad in range(0, 300, 60):
            main = self.compile("fpb_main", "extern int answer();\nextern int callit(int p);\nvoid padf() {\n"
                                "    asm {\n        ds " + str(pad) + "\n    }\n}\nint main() {\n    int fp;\n"
                                "    fp = &answer;\n    return callit(fp);\n}\n")
            with self.subTest(pad=pad):
                self.assertEqual(self.link_and_run("fpb", [main, lib]), 42)

    def test_cross_object_struct_and_char_global_through_pointers(self):
        lib = ("struct P { int x; char c; int y; };\nchar flag = -1;\n"
               "int sum(struct P *p) {\n    return p->x + p->c + p->y;\n}\n"
               "void setc(char *p) {\n    *p = 5;\n}\nint getflag() {\n    return flag;\n}\n"
               "char *flagp() {\n    return &flag;\n}\n")
        main = ("struct P { int x; char c; int y; };\nint main() {\n    struct P q;\n    q.x = 1000;\n    q.c = -3;\n"
                "    q.y = 20;\n    setc(flagp());\n    return sum(&q) + getflag() * 10000;\n}\n")
        decls = "int sum(struct P *p);\nvoid setc(char *p);\nint getflag();\nchar *flagp();\n"
        whole = lib + main.replace("struct P { int x; char c; int y; };\n", "")
        main_src = main.replace("int main()", decls + "int main()", 1)
        self.link_matches_whole_program("structs", main_src, lib, whole, 1017 + 50000 - 65536)

    def test_recursion_fits_the_hardware_stack(self):
        lib = "int sum(int n) {\n    if (n == 0) return 0;\n    return n + sum(n - 1);\n}\n"
        self.link_matches_whole_program("rec8051", "int sum(int n);\nint main() { return sum(9); }\n", lib,
                                        lib + "int main() { return sum(9); }\n", 45)
        self.link_matches_whole_program("rec8052", "int sum(int n);\nint main() { return sum(30); }\n", lib,
                                        lib + "int main() { return sum(30); }\n", 465, cpu="8052")

    def test_acall_within_an_object_is_relocated_and_page_checked(self):
        lib_src = ("int r;\nint viaacall() {\n    asm {\n        acall helper\n        sjmp done\n"
                   "helper:\n        mov dptr, #g_r\n        mov a, #77\n        movx @dptr, a\n        inc dptr\n"
                   "        clr a\n        movx @dptr, a\n        ret\ndone:\n    }\n    return r;\n}\n")
        lib = self.compile("acall_lib", lib_src)
        main = self.compile("acall_main", "int viaacall();\nint main() {\n    return viaacall();\n}\n")
        self.assertEqual(self.link_and_run("acall", [main, lib]), 77)
        # Push the library to straddle the 0x800 page boundary: the ACALL and its target end up
        # in different 2K pages, which the linker must refuse rather than mis-encode.
        for pad in range(0x700, 0x800, 8):
            far = self.compile("acall_far", "int viaacall();\nvoid padf() {\n    asm {\n        ds " + str(pad) +
                               "\n    }\n}\nint main() {\n    return viaacall();\n}\n")
            result, _ = self.link("acall_far", [far, lib])
            if result.returncode != 0:
                self.assertIn("outside that instruction's 2K page", result.stderr)
                return
            self.assertEqual(self.run_image(BUILD / "acall_far.raw"), 77)
        self.fail("no padding put the ACALL and its target in different 2K pages")

    def test_long_arithmetic_is_rejected_not_miscompiled(self):
        result = self.compile("long", "long f(long a, long b) {\n    return a * b;\n}\n"
                              "int main() {\n    return f(70000L, 3L) == 210000L;\n}\n", expect_ok=False)
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("'long'/'long long' arithmetic isn't supported on this target", result.stderr)

    def test_short_branch_to_another_object_is_rejected(self):
        result = self.compile("rel_ext", "int main() {\n    asm {\n        sjmp elsewhere\n    }\n    return 0;\n}\n",
                              expect_ok=False)
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("line 3: asm { ... }: branch target 'elsewhere' must be defined in this object", result.stderr)


if __name__ == "__main__":
    unittest.main()
