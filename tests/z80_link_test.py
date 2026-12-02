from pathlib import Path
import subprocess
import sys
import unittest


ROOT = Path(__file__).resolve().parents[1]
RCC = Path(sys.argv.pop(1) if len(sys.argv) > 1 else ROOT / "build/bin/rcc").resolve()
BUILD = ROOT / "build/z80-link-tests"
SIM = ROOT / "tests/z80_sim.py"


# Separately compiled Z80 objects linked with `--link` and run on z80-python's Z80 core
# (tests/z80_sim.py). The linker's synthesized entry object defines every shared memory cell the
# objects defer to it - ac/_bc/cx/dx/ptr and the wide (`long`/`long long`) scratch cells - so a
# linked program must compute exactly what the same source compiled as one file does.
class Z80LinkTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        BUILD.mkdir(parents=True, exist_ok=True)

    def compile(self, stem, source, fmt="coff", target="z80"):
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

    def link(self, stem, objects, target="z80", fmt="raw"):
        output = BUILD / f"{stem}.{fmt}"
        result = subprocess.run(
            [str(RCC), "--link", f"--target={target}", f"--format={fmt}", f"--out={output}"] + [str(o) for o in objects],
            capture_output=True, text=True,
        )
        self.assertEqual(result.returncode, 0, result.stderr)
        return output

    def link_and_run(self, stem, objects):
        return self.run_image(self.link(stem, objects))

    def link_matches_whole_program(self, stem, main_source, lib_source, whole_source, expected):
        main_obj = self.compile(f"{stem}_main", main_source)
        lib_obj = self.compile(f"{stem}_lib", lib_source)
        self.assertEqual(self.link_and_run(stem, [main_obj, lib_obj]), expected)
        self.assertEqual(self.run_image(self.compile(f"{stem}_whole", whole_source, "raw")), expected)

    def test_cross_object_call_with_a_parameter(self):
        main_obj = self.compile("param_main", "int helper(int x);\nint main() {\n    return helper(1);\n}\n")
        lib_obj = self.compile("param_lib", "int helper(int x) {\n    return x + 41;\n}\n")
        self.assertEqual(self.link_and_run("param", [main_obj, lib_obj]), 42)

    # `long` arithmetic goes through the wa*/wb*/wr*/wret* scratch cells, which only the linker's
    # entry object defines under separate compilation.
    def test_cross_object_long_return_value(self):
        lib = "long grow(long a) {\n    long b;\n    b = a + 1;\n    return b;\n}\n"
        main = "int main() {\n    long q;\n    q = grow(100000);\n    return q == 100001;\n}\n"
        self.link_matches_whole_program("long_ret", "extern long grow(long a);\n" + main, lib, lib + main, 1)

    def test_cross_object_long_multiply_divide(self):
        lib = ("long scale(long a, long b) {\n    return a * b / 7 % 100000;\n}\n"
               "long long big(long long a) {\n    return a * a / -3;\n}\n")
        main = ("int main() {\n    long r;\n    long long q;\n    r = scale(123456, 789);\n    q = big(3000000);\n"
                "    return (r == 15254) + (q == -3000000000000LL) * 2;\n}\n")
        self.link_matches_whole_program(
            "long_muldiv", "extern long scale(long a, long b);\nextern long long big(long long a);\n" + main, lib,
            lib + main, 3,
        )

    def test_cross_object_wide_shift_by_a_call(self):
        lib = "long count(long x) {\n    return x - 2;\n}\n"
        main = "int main() {\n    long v;\n    v = 5;\n    v = v << (int)count(5);\n    return (int)v;\n}\n"
        self.link_matches_whole_program("wide_shift", "extern long count(long x);\n" + main, lib, lib + main, 40)

    # Globals defined in an object without `main`, initialized and not, keep their values.
    def test_globals_defined_outside_main_object(self):
        lib = "int zero;\nint seven = 7;\nlong big = 70000;\nchar tag = 107;\n"
        main = ("extern int zero;\nextern int seven;\nextern long big;\nextern char tag;\n"
                "int main() {\n    return zero + seven + (big == 70000) * 10 + (tag == 107) * 100;\n}\n")
        main_obj = self.compile("globals_main", main)
        lib_obj = self.compile("globals_lib", lib)
        self.assertEqual(self.link_and_run("globals", [main_obj, lib_obj]), 117)

    # A reference into another object's array keeps its offset.
    def test_cross_object_array_element_and_string(self):
        lib = "int table[4] = {10, 20, 30, 40};\nchar *name() {\n    return \"hello\";\n}\n"
        main = ("extern int table[4];\nextern char *name();\n"
                "int main() {\n    char *s;\n    s = name();\n    return table[2] + table[3] + s[4];\n}\n")
        main_obj = self.compile("array_main", main)
        lib_obj = self.compile("array_lib", lib)
        self.assertEqual(self.link_and_run("array", [main_obj, lib_obj]), 30 + 40 + ord("o"))

    # An asm operand naming another object's symbol plus an offset keeps the offset once linked.
    def test_cross_object_asm_operand_addend(self):
        lib_obj = self.compile("addend_lib", "int table[4] = {10, 20, 30, 40};\n")
        main_obj = self.compile(
            "addend_main",
            "int got;\nint main() {\n    asm {\n        ld hl, [g_table+4]\n        ld de, g_table+6\n"
            "        ld a, [de]\n        ld e, a\n        ld d, 0\n        add hl, de\n        ld [g_got], hl\n    }\n"
            "    return got;\n}\n",
        )
        self.assertEqual(self.link_and_run("addend", [main_obj, lib_obj]), 70)

    def test_cross_object_asm_label(self):
        lib_obj = self.compile(
            "asm_lib",
            "int stash;\nvoid setup() {\n    asm {\n        jp setup_end\nadd_five:\n        ld hl, [g_stash]\n"
            "        ld de, 5\n        add hl, de\n        ld [g_stash], hl\n        ret\nsetup_end:\n    }\n}\n",
        )
        main_obj = self.compile(
            "asm_main",
            "extern int stash;\nextern void setup();\nint main() {\n    stash = 30;\n    setup();\n"
            "    asm {\n        call add_five\n        call add_five\n    }\n    return stash;\n}\n",
        )
        self.assertEqual(self.link_and_run("asm", [main_obj, lib_obj]), 40)

    def test_cross_object_relative_jump_is_rejected(self):
        source_path = BUILD / "jr_extern.c"
        source_path.write_text("int main() {\n    asm {\n        jr elsewhere\n    }\n    return 0;\n}\n")
        out = BUILD / "jr_extern.o"
        out.unlink(missing_ok=True)
        result = subprocess.run(
            [str(RCC), "--target=z80", "--format=coff", f"--out={out}", str(source_path)], capture_output=True, text=True
        )
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("line 3: asm { ... }: 'jr' can't reach external symbol 'elsewhere'", result.stderr)
        self.assertFalse(out.exists())

    # The ColecoVision and MSX linkers synthesize their own entry objects; both define the wide
    # scratch cells too.
    def test_cartridge_linkers_define_the_wide_cells(self):
        for target, fmt in (("z80-coleco", "colecorom"), ("z80-msx", "msxrom")):
            obj = self.compile(f"cart_{fmt}", "long g;\nint main() {\n    g = g * 3 + 1;\n    return (int)(g >> 1);\n}\n",
                               target=target)
            image = self.link(f"cart_{fmt}", [obj], target=target, fmt=fmt)
            self.assertGreater(image.stat().st_size, 0)

    def compile_fails(self, stem, source, target="z80-coleco"):
        source_path = BUILD / f"{stem}.c"
        source_path.write_text(source)
        result = subprocess.run(
            [str(RCC), f"--target={target}", "--format=coff", f"--out={BUILD / (stem + '.o')}", str(source_path)],
            capture_output=True, text=True,
        )
        self.assertNotEqual(result.returncode, 0)
        return result.stderr

    # `label: ram N` reserves RAM rather than image bytes: a 16-bit reference to it relocates
    # against the object's RAM base, so it can't land in an 8-bit field, and it needs a label.
    def test_ram_label_rejected_in_a_byte_field(self):
        err = self.compile_fails("ram_byte", "int main() {\n    asm {\n        ld a, buf\n        ret\n"
                                 "buf: ram 2\n    }\n    return 0;\n}\n")
        self.assertIn("'ram' label's address only fits a 16-bit address or value field", err)

    def test_ram_without_a_label_is_rejected(self):
        err = self.compile_fails("ram_nolabel", "int main() {\n    asm {\n        ram 2\n    }\n    return 0;\n}\n")
        self.assertIn("'ram' reserves storage for exactly one label", err)

    def test_rambase_rejected_in_an_object(self):
        err = self.compile_fails("rambase_obj", "int main() {\n    asm {\n        rambase 28672\n    }\n"
                                 "    return 0;\n}\n")
        self.assertIn("'rambase' can't be used in a relocatable object", err)

    # Plain z80 keeps globals as bytes in the image; z80-coleco reserves them in RAM, so its
    # object's image is smaller by the uninitialized global's size.
    def test_coleco_globals_take_no_image_bytes(self):
        source = "int table[100];\nint main() {\n    table[3] = 4;\n    return table[3];\n}\n"
        plain = self.compile("img_plain", source).stat().st_size
        coleco = self.compile("img_coleco", source, target="z80-coleco").stat().st_size
        self.assertGreaterEqual(plain - coleco, 200)


if __name__ == "__main__":
    unittest.main()
