from pathlib import Path
import subprocess
import sys
import unittest


ROOT = Path(__file__).resolve().parents[1]
RCC = Path(sys.argv.pop(1) if len(sys.argv) > 1 else ROOT / "build/bin/rcc").resolve()
BUILD = ROOT / "build/m6809-link-tests"


# Regression test for a bug where `--target=6809`'s COFF machine ID (0x6809)
# was missing from FileFormat.cpp's detectFileFormat() allowlist, so every
# `--link` step silently mis-sniffed a 6809 object as a Raw binary instead of
# COFF - corrupting the symbol table before GenericLinker ever saw it, and
# surfacing as a misleading "undefined symbol" error naming the wrong symbol.
class M6809LinkTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        BUILD.mkdir(parents=True, exist_ok=True)

    def compile(self, stem, source):
        source_path = BUILD / f"{stem}.c"
        object_path = BUILD / f"{stem}.o"
        source_path.write_text(source)
        result = subprocess.run(
            [str(RCC), "--target=6809", "--format=coff", f"--out={object_path}", str(source_path)],
            capture_output=True, text=True,
        )
        self.assertEqual(result.returncode, 0, result.stderr)
        return object_path

    def test_coff_object_is_detected_as_coff_not_raw(self):
        # The bug's root cause, directly: a 6809 object's first two bytes are
        # its little-endian COFF machine ID (0x6809 -> 09 68), which must be
        # in detectFileFormat()'s known-machines set.
        obj = self.compile("sniff", "int main() { return 1; }\n")
        data = obj.read_bytes()
        self.assertEqual(data[0], 0x09)
        self.assertEqual(data[1], 0x68)

    def test_cross_object_call_links_successfully(self):
        # The bug's symptom: linking two objects where main.o calls a
        # function defined in lib.o used to fail with a misleading
        # "undefined symbol 'fn_main'" (main.o's own object misread as Raw).
        main_obj = self.compile("main", "int helper();\nint main() {\n    return helper();\n}\n")
        lib_obj = self.compile("lib", "int helper() {\n    return 42;\n}\n")
        output = BUILD / "out.raw"
        result = subprocess.run(
            [str(RCC), "--link", "--target=6809", "--format=raw", f"--out={output}", str(main_obj), str(lib_obj)],
            capture_output=True, text=True,
        )
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertGreater(output.stat().st_size, 0)

    def test_single_object_with_genuinely_undefined_symbol_names_it_correctly(self):
        # Without lib.o, `helper` really is undefined - this must fail, but
        # naming the actual missing symbol, not some other one (the bug's
        # tell: it named 'fn_main', which IS defined, instead of 'fn_helper').
        main_obj = self.compile("main_alone", "int helper();\nint main() {\n    return helper();\n}\n")
        output = BUILD / "out_alone.raw"
        result = subprocess.run(
            [str(RCC), "--link", "--target=6809", "--format=raw", f"--out={output}", str(main_obj)],
            capture_output=True, text=True,
        )
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("fn_helper", result.stderr)
        self.assertNotIn("fn_main", result.stderr)

    def link(self, target, output, *objects):
        return subprocess.run(
            [str(RCC), "--link", f"--target={target}", "--format=raw", f"--out={output}"]
            + [str(o) for o in objects],
            capture_output=True, text=True,
        )

    def run_flat(self, path):
        sys.path.insert(0, str(ROOT / "tests"))
        from m6809_cpu import CPU6809
        mem = bytearray(0x10000)
        data = path.read_bytes()
        mem[0x3000:0x3000 + len(data)] = data
        cpu = CPU6809(mem.__getitem__, mem.__setitem__)
        cpu.pc = 0x3000
        for _ in range(200000):
            pc = cpu.pc
            cpu.step()
            if cpu.pc == pc:
                return cpu.d
        self.fail("program never reached the halt loop")

    # The wide (long) scratch cells wa0-wa3, wb0-wb3, wret0-wret3 and wacc are referenced by a
    # separately compiled object and defined once, by the linker's entry object.
    def test_long_arithmetic_across_objects_links_and_runs(self):
        main_obj = self.compile(
            "wide_main",
            "long scale(long v);\nint main() {\n    long r;\n    r = scale(70000);\n"
            "    if (r != 140005) return 2;\n    return 1;\n}\n",
        )
        lib_obj = self.compile("wide_lib", "long scale(long v) {\n    return v + v + 5;\n}\n")
        output = BUILD / "wide.raw"
        result = self.link("6809", output, main_obj, lib_obj)
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(self.run_flat(output), 1)

    def test_unsigned_compare_against_large_literal_links_and_runs(self):
        obj = self.compile(
            "wide_compare",
            "unsigned v;\nint main() {\n    v = 0xABCD;\n    if (v != 0xABCD) return 2;\n"
            "    if (v == 0xABCE) return 3;\n    return 1;\n}\n",
        )
        output = BUILD / "wide_compare.raw"
        result = self.link("6809", output, obj)
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(self.run_flat(output), 1)

    def run_vectrex(self, path):
        sys.path.insert(0, str(ROOT / "tests"))
        from vectrex_sim import VectrexSim
        return VectrexSim(str(path)).run(limit=200000)

    def test_long_arithmetic_object_links_and_runs_for_vectrex(self):
        obj = self.compile("wide_vectrex", "long v;\nint main() {\n    v = v + 70000;\n    return v == 70000;\n}\n")
        output = BUILD / "wide_vectrex.raw"
        result = self.link("6809-vectrex", output, obj)
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(self.run_vectrex(output), 1)

    def test_long_arithmetic_across_objects_links_and_runs_for_vectrex(self):
        main_obj = self.compile(
            "wide_vectrex_main",
            "long scale(long v);\nint main() {\n    long r;\n    r = scale(-70000);\n"
            "    if (r != -139995) return 2;\n    return 1;\n}\n",
        )
        lib_obj = self.compile("wide_vectrex_lib", "long scale(long v) {\n    return v + v + 5;\n}\n")
        output = BUILD / "wide_vectrex_cross.raw"
        result = self.link("6809-vectrex", output, main_obj, lib_obj)
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(self.run_vectrex(output), 1)

    def compile_whole(self, target, stem, source):
        source_path = BUILD / f"{stem}.c"
        output = BUILD / f"{stem}.raw"
        source_path.write_text(source)
        result = subprocess.run(
            [str(RCC), f"--target={target}", "--format=raw", f"--out={output}", str(source_path)],
            capture_output=True, text=True,
        )
        self.assertEqual(result.returncode, 0, result.stderr)
        return output

    # A single-file --target=6809-vectrex build is a cartridge image: the header at $0000, then
    # `lds #$CBEA` where the BIOS enters.
    def test_whole_program_vectrex_image_is_a_cartridge(self):
        output = self.compile_whole("6809-vectrex", "whole_vectrex", "int main() {\n    return 42;\n}\n")
        data = output.read_bytes()
        self.assertEqual(data[0:11], b"g GCE 2024\x80")
        self.assertEqual(data[17:22], b"RCC\x80\x00")
        self.assertEqual(data[22:26], bytes([0x10, 0xCE, 0xCB, 0xEA]))
        self.assertEqual(self.run_vectrex(output), 42)

    def test_whole_program_plain_6809_image_is_unchanged(self):
        output = self.compile_whole("6809", "whole_6809", "int main() {\n    return 42;\n}\n")
        data = output.read_bytes()
        self.assertEqual(data[0:4], bytes([0x10, 0xCE, 0x7F, 0x00]))
        self.assertEqual(self.run_flat(output), 42)

if __name__ == "__main__":
    unittest.main()
