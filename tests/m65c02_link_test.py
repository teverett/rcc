from pathlib import Path
import subprocess
import sys
import unittest


ROOT = Path(__file__).resolve().parents[1]
RCC = Path(sys.argv.pop(1) if len(sys.argv) > 1 else ROOT / "build/bin/rcc").resolve()
BUILD = ROOT / "build/m65c02-link-tests"
sys.path.insert(0, str(ROOT / "tests"))

import m65c02_sim  # noqa: E402
from py65.devices.mpu6502 import MPU as Nmos6502  # noqa: E402


def run_6502(data, base=0x0600):
    mpu = Nmos6502()
    mpu.memory[base:base + len(data)] = data
    mpu.pc = base
    for _ in range(2_000_000):
        pc = mpu.pc
        mpu.step()
        if mpu.pc == pc:
            break
    else:
        return None
    val = mpu.memory[2] | (mpu.memory[3] << 8)
    return val - 0x10000 if val >= 0x8000 else val


# Separately compiled 65C02 objects linked with `--link` and run on py65's 65C02 core
# (tests/m65c02_sim.py). Calls and global references between objects are abs16 relocations;
# an address split into ldai/ldai_hi bytes is relocated by name. A linked program must compute
# exactly what the same source compiled as one file does. The sibling 6502 target shares the
# linker and the call-through-pointer sequence, so a few cases also run on py65's NMOS core.
class M65c02LinkTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        BUILD.mkdir(parents=True, exist_ok=True)

    def compile(self, stem, source, fmt="coff", target="65c02"):
        source_path = BUILD / f"{stem}.c"
        object_path = BUILD / f"{stem}.{'o' if fmt != 'raw' else 'raw'}"
        source_path.write_text(source)
        result = subprocess.run(
            [str(RCC), f"--target={target}", f"--format={fmt}", f"--out={object_path}", str(source_path)],
            capture_output=True, text=True,
        )
        self.assertEqual(result.returncode, 0, result.stderr)
        return object_path

    def run_image(self, image, target="65c02"):
        data = Path(image).read_bytes()
        result = run_6502(data) if target == "6502" else m65c02_sim.run(data)
        self.assertIsNotNone(result, "simulator never reached the halt loop")
        return result

    def link(self, stem, objects, target="65c02"):
        output = BUILD / f"{stem}.raw"
        return subprocess.run(
            [str(RCC), "--link", f"--target={target}", "--format=raw", f"--out={output}"] + [str(o) for o in objects],
            capture_output=True, text=True,
        ), output

    def link_and_run(self, stem, objects, target="65c02"):
        result, output = self.link(stem, objects, target)
        self.assertEqual(result.returncode, 0, result.stderr)
        return self.run_image(output, target)

    def link_matches_whole_program(self, stem, main_source, lib_source, whole_source, expected, target="65c02"):
        main_obj = self.compile(f"{stem}_main", main_source, target=target)
        lib_obj = self.compile(f"{stem}_lib", lib_source, target=target)
        self.assertEqual(self.link_and_run(stem, [main_obj, lib_obj], target), expected)
        whole = self.compile(f"{stem}_whole", whole_source, "raw", target=target)
        self.assertEqual(self.run_image(whole, target), expected)

    def test_cross_object_call_with_parameters(self):
        lib = "int sub(int a, int b) {\n    return a - b;\n}\n"
        main = "int main() {\n    return sub(50, 8);\n}\n"
        self.link_matches_whole_program("param", "int sub(int a, int b);\n" + main, lib, lib + main, 42)

    def test_cross_object_recursion_with_locals(self):
        lib = ("int sum(int n) {\n    int rest;\n    if (n == 0) return 0;\n    rest = sum(n - 1);\n"
               "    return n + rest;\n}\n")
        main = "int main() { return sum(10); }\n"
        self.link_matches_whole_program("rec", "extern int sum(int n);\n" + main, lib, lib + main, 55)

    def test_cross_object_long_return_and_arithmetic(self):
        lib = ("long total;\nvoid add(long v) {\n    total = total + v;\n}\n"
               "long grow(long a) {\n    long b;\n    b = a * 3 + 1;\n    return b;\n}\n")
        main = ("int main() {\n    long i;\n    for (i = 0; i < 4; i = i + 1) add(70000);\n"
                "    return total == 280000 && grow(100000) == 300001 && (total >> 16) == 4;\n}\n")
        decls = "extern long total;\nextern void add(long v);\nextern long grow(long a);\n"
        self.link_matches_whole_program("long_arith", decls + main, lib, lib + main, 1)

    def test_cross_object_long_division_and_shifts(self):
        lib = ("long ldiv(long a, long b) {\n    return a / b + a % b;\n}\n"
               "unsigned long umix(unsigned long a, unsigned long b) {\n    return (a >> 3) ^ (b << 5);\n}\n"
               "int lcmp(long a, long b) {\n    return (a < b) + 2 * (a > b) + 4 * (a == b);\n}\n")
        main = ("int main() {\n    int ok = 0;\n    if (ldiv(1000000L, 7L) == 142858L) ok += 1;\n"
                "    if (umix(0x12345678UL, 0x01020304UL) == ((0x12345678UL >> 3) ^ (0x01020304UL << 5))) ok += 2;\n"
                "    if (lcmp(-70000L, 5L) == 1 && lcmp(70000L, 5L) == 2 && lcmp(65536L, 65536L) == 4) ok += 4;\n"
                "    return ok;\n}\n")
        decls = ("long ldiv(long a, long b);\nunsigned long umix(unsigned long a, unsigned long b);\n"
                 "int lcmp(long a, long b);\n")
        self.link_matches_whole_program("long_div", decls + main, lib, lib + main, 7)

    def test_cross_object_int_argument_widened_to_long(self):
        lib = ("long neg(long v) {\n    return -v;\n}\n"
               "unsigned long uwiden(unsigned int u) {\n    return u;\n}\n")
        main = ("int main() {\n    int i = 300;\n    long r = neg(i);\n"
                "    return r == -300L && (int)(r >> 16) == -1 && uwiden(65535u) == 65535UL;\n}\n")
        decls = "long neg(long v);\nunsigned long uwiden(unsigned int u);\n"
        self.link_matches_whole_program("widen", decls + main, lib, lib + main, 1)

    def test_cross_object_struct_through_pointer(self):
        struct = "struct P { int x; long y; char c; };\n"
        lib = (struct + "struct P gp;\nvoid initp() {\n    gp.x = 3;\n    gp.y = 70000;\n    gp.c = 5;\n}\n"
               "int sum(struct P *p) {\n    return p->x + (int)(p->y >> 16) + p->c;\n}\n")
        main = ("int main() {\n    struct P q;\n    initp();\n    q.x = 10;\n    q.y = 0x30000;\n    q.c = 2;\n"
                "    return sum(&gp) + sum(&q) * 100;\n}\n")
        decls = "extern struct P gp;\nextern void initp();\nextern int sum(struct P *p);\n"
        self.link_matches_whole_program("struct", struct + decls + main, lib, lib + main, 1509)

    def test_cross_object_char_and_array_globals(self):
        lib = "char tag = -5;\nunsigned char ub = 200;\nint table[4] = {10, 20, 30, 40};\nlong ltab[3];\n"
        main = ("extern char tag;\nextern unsigned char ub;\nextern int table[4];\nextern long ltab[3];\n"
                "int main() {\n    int s = tag;\n    int i;\n    for (i = 0; i < 4; i++) s = s + table[i];\n"
                "    for (i = 0; i < 3; i++) ltab[i] = -70000L + i;\n"
                "    return s + (ub + 100 == 300) + (ltab[2] == -69998L);\n}\n")
        main_obj = self.compile("glob_main", main)
        lib_obj = self.compile("glob_lib", lib)
        self.assertEqual(self.link_and_run("glob", [main_obj, lib_obj]), 97)

    # A call through a function pointer pushes no hand-built return address, so it returns
    # correctly wherever its object lands; each main_pad shifts the library object's base by a
    # different amount, crossing page boundaries.
    def check_function_pointer_at_every_base(self, target):
        lib_src = ("int answer() {\n    return 42;\n}\nvoid padl() {\n    asm {\n" + "        db 0\n" * 128 +
                   "    }\n}\nint callit(int p) {\n    return (p)();\n}\n")
        lib = self.compile(f"fp_{target}_lib", lib_src, target=target)
        for main_pad in range(0, 256, 16):
            main_src = ("extern int answer();\nextern int callit(int p);\nvoid padf() {\n    asm {\n" +
                        "        db 0\n" * main_pad + "    }\n}\nint main() {\n    int fp;\n    fp = &answer;\n"
                        "    return callit(fp);\n}\n")
            main = self.compile(f"fp_{target}_main", main_src, target=target)
            with self.subTest(target=target, main_pad=main_pad):
                self.assertEqual(self.link_and_run(f"fp_{target}", [main, lib], target), 42)

    def test_function_pointer_call_at_every_object_base(self):
        self.check_function_pointer_at_every_base("65c02")

    def test_6502_function_pointer_call_at_every_object_base(self):
        self.check_function_pointer_at_every_base("6502")

    def check_string_literals_in_both_objects(self, target):
        lib = "static int x = 5;\nint getx() {\n    char *s = \"hi\";\n    return x + s[1];\n}\n"
        main = ("static int x = 7;\nextern int getx();\nint main() {\n    char *t = \"AB\";\n"
                "    return getx() * 10 + x + t[0];\n}\n")
        lib_obj = self.compile(f"str_{target}_lib", lib, target=target)
        main_obj = self.compile(f"str_{target}_main", main, target=target)
        self.assertEqual(self.link_and_run(f"str_{target}", [main_obj, lib_obj], target), (5 + 105) * 10 + 7 + 65)

    def test_string_literals_in_both_objects(self):
        self.check_string_literals_in_both_objects("65c02")

    def test_6502_string_literals_in_both_objects(self):
        self.check_string_literals_in_both_objects("6502")

    # Two objects' asm blocks each define a label with the same name and take its address as
    # ldai/ldai_hi bytes; each object must get its own label's address.
    def check_same_local_label_in_both_objects(self, target):
        def source(name, value):
            return (f"int {name}_r;\nint {name}() {{\n    asm {{\n        ldai Ldata\n        sta ptr\n"
                    f"        ldai_hi Ldata\n        sta ptr+1\n        ldyi 0\n        ldaind ptr\n"
                    f"        sta g_{name}_r\n        jmp Lskip\n    Ldata:\n        db {value}\n    Lskip:\n"
                    f"    }}\n    return {name}_r;\n}}\n")
        lib_obj = self.compile(f"lbl_{target}_lib", source("libval", 7), target=target)
        main_obj = self.compile(
            f"lbl_{target}_main",
            source("mainval", 5) + "extern int libval();\nint main() {\n    return libval() * 10 + mainval();\n}\n",
            target=target,
        )
        self.assertEqual(self.link_and_run(f"lbl_{target}", [main_obj, lib_obj], target), 75)
        self.assertEqual(self.link_and_run(f"lbl_{target}_rev", [lib_obj, main_obj], target), 75)

    def test_same_local_label_in_both_objects(self):
        self.check_same_local_label_in_both_objects("65c02")

    def test_6502_same_local_label_in_both_objects(self):
        self.check_same_local_label_in_both_objects("6502")

    # An asm block's label in one object is reachable by name from another object's asm block.
    def test_cross_object_asm_label_and_cmos_instructions(self):
        lib_obj = self.compile(
            "asm_lib",
            "int stash;\nvoid setup() {\n    asm {\n        bra setup_end\nadd_five:\n        clc\n"
            "        lda g_stash\n        adci 5\n        sta g_stash\n        rts\nsetup_end:\n    }\n}\n",
        )
        main_obj = self.compile(
            "asm_main",
            "extern int stash;\nextern void setup();\nint main() {\n    stash = 30;\n    setup();\n"
            "    asm {\n        jsr add_five\n        ldxi 0\n        jmp (Ljt+x)\n    Ljt:\n        dblo Lnext\n"
            "        dbhi Lnext\n    Lnext:\n        jsr add_five\n        stz g_stash+1\n    }\n    return stash;\n}\n",
        )
        self.assertEqual(self.link_and_run("asm", [main_obj, lib_obj]), 40)

    def test_branch_to_another_object_is_rejected(self):
        source_path = BUILD / "rel_ext.c"
        source_path.write_text("int main() {\n    asm {\n        beq elsewhere\n    }\n    return 0;\n}\n")
        result = subprocess.run(
            [str(RCC), "--target=65c02", "--format=coff", f"--out={BUILD / 'rel_ext.o'}", str(source_path)],
            capture_output=True, text=True,
        )
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("line 3: asm { ... }: 'beq' target must be a label in this same object", result.stderr)

    def test_6502_objects_do_not_link_with_65c02_objects(self):
        main_obj = self.compile("mix_main", "int f();\nint main() {\n    return f();\n}\n")
        lib_obj = self.compile("mix_lib", "int f() {\n    return 1;\n}\n", target="6502")
        result, _ = self.link("mix", [main_obj, lib_obj])
        self.assertNotEqual(result.returncode, 0)


if __name__ == "__main__":
    unittest.main()
