from pathlib import Path
import subprocess
import sys
import unittest


ROOT = Path(__file__).resolve().parents[1]
RCC = Path(sys.argv.pop(1) if len(sys.argv) > 1 else ROOT / "build/bin/rcc").resolve()
BUILD = ROOT / "build/define-flag-tests"


# -D<name>/-D<name>=<value> (src/main.cpp's own flag parsing, merged into predefinedMacros
# after every --target's own built-in macro - see main.cpp's own comment on that chain).
class DefineFlagTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        BUILD.mkdir(parents=True, exist_ok=True)

    def run_rcc(self, *args):
        return subprocess.run([str(RCC), *[str(a) for a in args]], capture_output=True, text=True, cwd=BUILD)

    def test_dash_d_name_equals_value_defines_macro(self):
        source = BUILD / "value_form.c"
        source.write_text("int main() { return THE_VALUE; }\n")

        without_d = self.run_rcc("--target=pdp7", "--format=asm", source)
        self.assertNotEqual(without_d.returncode, 0, "expected failure without -D")

        with_d = self.run_rcc("--target=pdp7", "--format=asm", "-DTHE_VALUE=42", source)
        self.assertEqual(with_d.returncode, 0, with_d.stderr)
        self.assertIn("42", with_d.stdout)

    def test_dash_d_space_form_defines_macro(self):
        source = BUILD / "space_form.c"
        source.write_text("int main() { return OTHER_VALUE; }\n")

        result = self.run_rcc("--target=pdp7", "--format=asm", "-D", "OTHER_VALUE=17", source)
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertIn("17", result.stdout)

    def test_dash_d_without_value_defaults_to_one(self):
        source = BUILD / "bare_name.c"
        source.write_text("#ifdef FLAG\nint main() { return FLAG; }\n#else\nint main() { return 0; }\n#endif\n")

        result = self.run_rcc("--target=pdp7", "--format=asm", "-DFLAG", source)
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertIn("1", result.stdout)

    def test_dash_d_overrides_builtin_target_macro(self):
        source = BUILD / "override_builtin.c"
        source.write_text("int main() { return __PDP7__; }\n")

        result = self.run_rcc("--target=pdp7", "--format=asm", "-D__PDP7__=9", source)
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertIn("9", result.stdout)

    def test_dash_d_rejected_with_link(self):
        result = self.run_rcc("--link", "--target=pdp7", "--format=list", "-DFOO=1", "nonexistent.o")
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("-D", result.stderr)
        self.assertIn("--link", result.stderr)

    def test_dash_d_missing_name_errors(self):
        source = BUILD / "missing_name.c"
        source.write_text("int main() { return 0; }\n")

        result = self.run_rcc("--target=pdp7", "--format=asm", "-D=1", source)
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("-D", result.stderr)


if __name__ == "__main__":
    unittest.main()
