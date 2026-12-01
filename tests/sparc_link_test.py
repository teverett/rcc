from pathlib import Path
import subprocess
import sys
import unittest


ROOT = Path(__file__).resolve().parents[1]
RCC = Path(sys.argv.pop(1) if len(sys.argv) > 1 else ROOT / "build/bin/rcc").resolve()
BUILD = ROOT / "build/sparc-link-tests"
sys.path.insert(0, str(ROOT / "tests"))

import sparc_qemu  # noqa: E402


# Separately compiled sparc objects linked with `--link --format=raw` and run on
# qemu-system-sparc -M none (tests/sparc_qemu.py). Addresses are sethi %hi / %lo pairs, CALL
# 30-bit displacements or `dw` words, all relocated by the linker; a linked program must compute
# exactly what the same source compiled as one file does.
class SparcLinkTest(unittest.TestCase):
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
            [str(RCC), "--target=sparc", f"--format={fmt}", f"--out={object_path}", str(source_path)],
            capture_output=True, text=True,
        )
        if expect_ok:
            self.assertEqual(result.returncode, 0, result.stderr)
        return object_path if expect_ok else result

    def run_image(self, image):
        result = sparc_qemu.run(image)
        self.assertIsNotNone(result, "qemu never reached the halt loop")
        return result

    def link_and_run(self, stem, objects):
        output = BUILD / f"{stem}.raw"
        result = subprocess.run(
            [str(RCC), "--link", "--target=sparc", "--format=raw", f"--out={output}"] + [str(o) for o in objects],
            capture_output=True, text=True,
        )
        self.assertEqual(result.returncode, 0, result.stderr)
        return self.run_image(output)

    def link_matches_whole_program(self, stem, main_source, lib_source, whole_source, expected, fmt="coff"):
        main_obj = self.compile(f"{stem}_main", main_source, fmt)
        lib_obj = self.compile(f"{stem}_lib", lib_source, fmt)
        self.assertEqual(self.link_and_run(stem, [main_obj, lib_obj]), expected)
        self.assertEqual(self.link_and_run(f"{stem}_rev", [lib_obj, main_obj]), expected)
        whole = self.compile(f"{stem}_whole", whole_source, "raw")
        self.assertEqual(self.run_image(whole), expected)

    # char/short arguments arrive as whole pushed words; on this big-endian target the value is in
    # the word's last bytes, including when the parameter's address is taken.
    def test_cross_object_calls_recursion_and_char_short_params(self):
        lib = ("int sub(int a, int b) {\n    return a - b;\n}\n"
               "int sum(int n) {\n    int rest;\n    if (n == 0) return 0;\n    rest = sum(n - 1);\n"
               "    return n + rest;\n}\n"
               "int narrow(char c, short s, unsigned char u, unsigned short us) {\n"
               "    return c * 1000 + s + u + us;\n}\n"
               "int viaaddr(char c) {\n    char *p = &c;\n    return *p;\n}\n")
        main = ("int main() {\n    return sub(50, 8) * 10000 + sum(10) * 100 + "
                "(narrow(-3, 1234, 250, 60000) == -3000 + 1234 + 250 + 60000) + (viaaddr(-9) == -9) * 2;\n}\n")
        decls = ("int sub(int a, int b);\nextern int sum(int n);\n"
                 "int narrow(char c, short s, unsigned char u, unsigned short us);\nint viaaddr(char c);\n")
        self.link_matches_whole_program("calls", decls + main, lib, lib + main, 42 * 10000 + 55 * 100 + 3)

    # An object whose data ends on an odd byte must still leave the next object's code (and its
    # word globals) 4-byte aligned, or the first instruction fetch or `ld` traps.
    def test_odd_sized_object_keeps_next_object_aligned(self):
        lib = "char tag = 3;\nint get() {\n    return tag;\n}\n"
        main = ("int counter = 1000;\nshort half = -2;\nextern int get();\nint main() {\n"
                "    counter = counter + get();\n    return counter + half;\n}\n")
        lib_obj = self.compile("odd_lib", lib)
        main_obj = self.compile("odd_main", main)
        self.assertEqual(self.link_and_run("odd", [lib_obj, main_obj]), 1001)
        self.assertEqual(self.link_and_run("odd_rev", [main_obj, lib_obj]), 1001)

    # The defining object has no `main`; its globals (initialized or not) are still laid out and
    # initialized in the linked image.
    def test_cross_object_globals_are_initialized(self):
        lib = ("int zeroed;\nint counter = 41;\nchar letters[3] = {7, -1, 9};\nshort shorts[2] = {-300, 300};\n"
               "long long wide = 4886718345;\nint bump() {\n    counter = counter + 1;\n    return counter;\n}\n")
        main = ("extern int counter;\nextern char letters[3];\nextern short shorts[2];\nextern long long wide;\n"
                "extern int bump();\nextern int zeroed;\nint main() {\n    int ok = 0;\n    if (bump() == 42 && zeroed == 0) ok += 1;\n"
                "    if (letters[1] == -1 && letters[2] == 9) ok += 2;\n"
                "    if (shorts[0] + shorts[1] == 0 && shorts[0] == -300) ok += 4;\n"
                "    if (wide == 0x123456789LL) ok += 8;\n    return ok;\n}\n")
        lib_obj = self.compile("glob_lib", lib)
        main_obj = self.compile("glob_main", main)
        self.assertEqual(self.link_and_run("glob", [main_obj, lib_obj]), 15)
        self.assertEqual(self.link_and_run("glob_rev", [lib_obj, main_obj]), 15)

    # Low words with bit 31 set: the low*low partial product's high word must come from UMUL.
    def test_cross_object_long_long_multiply_divide(self):
        lib = ("long long mulll(long long a, long long b) {\n    return a * b;\n}\n"
               "long long divll(long long a, long long b) {\n    return a / b;\n}\n"
               "long long modll(long long a, long long b) {\n    return a % b;\n}\n"
               "unsigned long long udivll(unsigned long long a, unsigned long long b) {\n    return a / b;\n}\n")
        main = ("int main() {\n    int ok = 0;\n"
                "    if (mulll(0xFFFFFFFFLL, 1) == 0xFFFFFFFFLL) ok += 1;\n"
                "    if (mulll(0x80000000LL, 0x80000000LL) == 0x4000000000000000LL) ok += 2;\n"
                "    if (mulll(-3, 0x100000001LL) == -0x300000003LL) ok += 4;\n"
                "    if (divll(0x123456789ALL, 16) == 0x123456789LL) ok += 8;\n"
                "    if (modll(-1000000000007LL, 1000) == -7) ok += 16;\n"
                "    if (udivll(0xFFFFFFFFFFFFFFFFULL, 3) == 0x5555555555555555ULL) ok += 32;\n"
                "    if (divll(-0x200000000LL, 2) == -0x100000000LL) ok += 64;\n    return ok;\n}\n")
        decls = ("long long mulll(long long a, long long b);\nlong long divll(long long a, long long b);\n"
                 "long long modll(long long a, long long b);\n"
                 "unsigned long long udivll(unsigned long long a, unsigned long long b);\n")
        self.link_matches_whole_program("wide", decls + main, lib, lib + main, 127)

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
        lib = (struct + "struct P gp;\nstruct P *gpp;\nvoid initp() {\n    gp.x = 3;\n    gp.y = 70000;\n"
               "    gp.c = 5;\n    gpp = &gp;\n}\n"
               "void initt(struct T *t, int n) {\n    int i;\n    for (i = 0; i < n; i++) {\n        t->a = i;\n"
               "        t->c = i * 2;\n        t = t + 1;\n    }\n}\n"
               "int sum(struct P *p) {\n    return p->x + (int)(p->y >> 16) + p->c;\n}\n")
        main = ("int main() {\n    struct P q;\n    struct T tarr[5];\n    struct T *tp;\n    initp();\n"
                "    initt(&tarr[0], 5);\n    tp = &tarr[4];\n"
                "    q.x = 10;\n    q.y = 0x30000;\n    q.c = 2;\n    return sum(gpp) + sum(&q) * 100 + "
                "tp->c * 10000 + tp[-1].a * 100000;\n}\n")
        decls = ("extern struct P gp;\nextern struct P *gpp;\nextern void initp();\n"
                 "extern void initt(struct T *t, int n);\nextern int sum(struct P *p);\n")
        self.link_matches_whole_program("struct", struct + decls + main, lib, lib + main,
                                        9 + 1500 + 80000 + 300000)

    # Function addresses taken in one object for functions in another: a plain variable, a global
    # table initializer and a local array initializer (each element an absolute address).
    def test_cross_object_function_pointers(self):
        lib = ("int f() {\n    return 42;\n}\nint g() {\n    return 7;\n}\n"
               "int table[2] = { f, g };\nint callit(int p) {\n    return (p)();\n}\n")
        main = ("int main() {\n    int fp;\n    int loc[3] = { g, 5, f };\n    fp = &f;\n"
                "    loc[1] = &g;\n"
                "    return callit(fp) * 10000 + (table[1])() * 100 + (loc[0])() + (loc[2])() * 1000 + "
                "(loc[1] == table[1]) * 100000;\n}\n")
        decls = "extern int f();\nextern int g();\nextern int table[2];\nextern int callit(int p);\n"
        self.link_matches_whole_program("fnptr", decls + main, lib, lib + main,
                                        420000 + 700 + 7 + 42000 + 100000)

    def test_string_literals_and_same_named_statics_in_both_objects(self):
        lib = "static int x = 5;\nint getx() {\n    char *s = \"hi\";\n    return x + s[1];\n}\n"
        main = ("static int x = 7;\nextern int getx();\nint main() {\n    char *t = \"AB\";\n"
                "    return getx() * 10 + x + t[0];\n}\n")
        lib_obj = self.compile("str_lib", lib)
        main_obj = self.compile("str_main", main)
        expected = (5 + 105) * 10 + 7 + 65
        self.assertEqual(self.link_and_run("str", [main_obj, lib_obj]), expected)
        self.assertEqual(self.link_and_run("str_rev", [lib_obj, main_obj]), expected)

    # Each object's asm block defines its own labels and reads a global by name; one object's asm
    # calls the other's C function (delay slot filled) and reads its global through `set`.
    def test_asm_blocks_across_objects(self):
        lib = ("int shared = 1000;\nint libval_r;\nint libval() {\n    asm {\n        ba lv_skip\n"
               "        mov 7,%g1\n        mov 99,%g1\n    lv_skip:\n        set g_libval_r,%g2\n"
               "        st %g1,[%g2]\n    }\n    return libval_r;\n}\n")
        main = ("extern int libval();\nint mainval_r;\nint main() {\n    asm {\n        call fn_libval\n"
                "        nop\n        set g_shared,%g2\n        ld [%g2],%g1\n        add %o0,%g1,%o0\n"
                "        sethi %hi(g_mainval_r),%g2\n        st %o0,[%g2+%lo(g_mainval_r)]\n    }\n"
                "    return mainval_r;\n}\n")
        lib_obj = self.compile("asm_lib", lib)
        main_obj = self.compile("asm_main", main)
        self.assertEqual(self.link_and_run("asm", [main_obj, lib_obj]), 1007)
        self.assertEqual(self.link_and_run("asm_rev", [lib_obj, main_obj]), 1007)

    # `call symbol+offset` to another object keeps its offset through the relocation: here it
    # skips the first of two return stubs, whose delay slots load different values.
    def test_cross_object_call_keeps_its_offset(self):
        lib = ("int stubs() {\n    asm {\n        ba st_end\n        nop\n    st_first:\n        retl\n"
               "        mov 5,%g1\n        retl\n        mov 9,%g1\n    st_end:\n    }\n    return 0;\n}\n")
        main = ("int r;\nint main() {\n    asm {\n        mov 0,%g1\n        call st_first+8\n        nop\n"
                "        set g_r,%g2\n        st %g1,[%g2]\n        call st_first\n        nop\n"
                "        ld [%g2],%g3\n        sll %g3,4,%g3\n        add %g3,%g1,%g3\n        st %g3,[%g2]\n"
                "    }\n    return r;\n}\n")
        lib_obj = self.compile("calloff_lib", lib)
        main_obj = self.compile("calloff_main", main)
        self.assertEqual(self.link_and_run("calloff", [main_obj, lib_obj]), 9 * 16 + 5)
        self.assertEqual(self.link_and_run("calloff_rev", [lib_obj, main_obj]), 9 * 16 + 5)

    def test_elf_and_aout_objects_link(self):
        lib = "long scale(long v) {\n    return v * 100000;\n}\n"
        main = "long scale(long v);\nint main() {\n    return scale(3) == 300000;\n}\n"
        for fmt in ("elf", "aout"):
            with self.subTest(fmt=fmt):
                main_obj = self.compile(f"fmt_{fmt}_main", main, fmt)
                lib_obj = self.compile(f"fmt_{fmt}_lib", lib, fmt)
                self.assertEqual(self.link_and_run(f"fmt_{fmt}", [main_obj, lib_obj]), 1)

    def test_cross_object_references_that_cannot_be_relocated_are_rejected(self):
        for stem, body, needle in (
                ("rel_be", "be elsewhere\n        nop", "'be' target 'elsewhere' must be defined in the same object"),
                ("rel_sethi", "sethi %hi(elsewhere),%g1\n        add %g1,4,%g1",
                 "in an object file, 'sethi %hi(symbol)' must be immediately followed by an instruction using")):
            with self.subTest(stem=stem):
                result = self.compile(stem, f"int main() {{\n    asm {{\n        {body}\n    }}\n    return 0;\n}}\n",
                                      expect_ok=False)
                self.assertNotEqual(result.returncode, 0)
                self.assertIn(f"line 3: asm {{ ... }}: {needle}", result.stderr)
                self.assertFalse((BUILD / f"{stem}.o").exists())

    def test_undefined_symbol_fails_at_link_time(self):
        main_obj = self.compile("undef_main", "extern int nothere();\nint main() {\n    return nothere();\n}\n")
        output = BUILD / "undef.raw"
        result = subprocess.run([str(RCC), "--link", "--target=sparc", "--format=raw", f"--out={output}", str(main_obj)],
                                capture_output=True, text=True)
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("undefined symbol 'fn_nothere'", result.stderr)


if __name__ == "__main__":
    unittest.main(verbosity=2)
