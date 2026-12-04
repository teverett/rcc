from pathlib import Path
import subprocess
import sys
import unittest


ROOT = Path(__file__).resolve().parents[1]
RCC = Path(sys.argv.pop(1) if len(sys.argv) > 1 else ROOT / "build/bin/rcc").resolve()
BUILD = ROOT / "build/include-path-and-s-input-tests"


# -I<dir> (src/main.cpp's own flag parsing, threaded through
# Frontend::parseAndMergeFile into Preprocessor.cpp's resolveInclude())
# and a bare .s source file (compileOneFile() reading it as already-
# generated target assembly text, bypassing the frontend/IR/codegen
# pipeline entirely - see docs/asm.md).
class IncludePathAndSInputTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        BUILD.mkdir(parents=True, exist_ok=True)

    def run_rcc(self, *args):
        return subprocess.run([str(RCC), *[str(a) for a in args]], capture_output=True, text=True, cwd=BUILD)

    def test_quoted_include_resolves_via_dash_i(self):
        header_dir = BUILD / "quoted_headers"
        header_dir.mkdir(exist_ok=True)
        (header_dir / "value.h").write_text("#define THE_VALUE 42\n")
        source = BUILD / "quoted_include.c"
        source.write_text('#include "value.h"\nint main() { return THE_VALUE; }\n')

        without_i = self.run_rcc("--target=pdp7", "--format=asm", source)
        self.assertNotEqual(without_i.returncode, 0, "expected failure without -I")

        with_i = self.run_rcc("--target=pdp7", "--format=asm", f"-I{header_dir}", source)
        self.assertEqual(with_i.returncode, 0, with_i.stderr)
        self.assertIn("42", with_i.stdout)

    def test_angled_include_resolves_via_dash_i_space_form(self):
        header_dir = BUILD / "angled_headers"
        header_dir.mkdir(exist_ok=True)
        (header_dir / "angled.h").write_text("#define ANGLED_VALUE 17\n")
        source = BUILD / "angled_include.c"
        source.write_text("#include <angled.h>\nint main() { return ANGLED_VALUE; }\n")

        result = self.run_rcc("--target=pdp7", "--format=asm", "-I", str(header_dir), source)
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertIn("17", result.stdout)

    def test_s_input_assembles_dump_asm_round_trip(self):
        source = BUILD / "roundtrip.c"
        source.write_text("int main() { return 9; }\n")
        dump = self.run_rcc("--target=pdp7", "--format=asm", "--dump-asm", source)
        self.assertEqual(dump.returncode, 0, dump.stderr)
        dumped_asm = BUILD / "build" / "roundtrip.s"
        self.assertTrue(dumped_asm.exists(), "expected --dump-asm to write build/roundtrip.s")

        reassembled = self.run_rcc("--target=pdp7", "--format=asm", dumped_asm)
        self.assertEqual(reassembled.returncode, 0, reassembled.stderr)
        self.assertEqual(reassembled.stdout, dump.stdout)

    def test_s_input_to_real_binary_format_matches_direct_compile(self):
        source = BUILD / "direct.c"
        source.write_text("int main() { return 5; }\n")
        self.run_rcc("--target=pdp7", "--format=asm", "--dump-asm", source)
        dumped_asm = BUILD / "build" / "direct.s"
        self.assertTrue(dumped_asm.exists())

        direct_out = BUILD / "direct_from_c.rim"
        from_c = self.run_rcc("--target=pdp7", "--format=rim", f"--out={direct_out}", source)
        self.assertEqual(from_c.returncode, 0, from_c.stderr)

        from_s_out = BUILD / "direct_from_s.rim"
        from_s = self.run_rcc("--target=pdp7", "--format=rim", f"--out={from_s_out}", dumped_asm)
        self.assertEqual(from_s.returncode, 0, from_s.stderr)

        self.assertEqual(direct_out.read_bytes(), from_s_out.read_bytes())

    def test_dash_i_rejected_with_link(self):
        result = self.run_rcc("--link", "--target=pdp7", "--format=list", "-I/tmp", "nonexistent.o")
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("-I", result.stderr)
        self.assertIn("--link", result.stderr)


if __name__ == "__main__":
    unittest.main()
