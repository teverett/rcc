from pathlib import Path
import subprocess
import sys
import unittest


ROOT = Path(__file__).resolve().parents[1]
RCC = Path(sys.argv.pop(1) if len(sys.argv) > 1 else ROOT / "build/bin/rcc").resolve()
BUILD = ROOT / "build/ns32k-link-tests"

# Every relocation kind the NS32000 objects carry, each naming a symbol in the other object: an
# absolute address in a displacement (`@g_lib_val+4`), a PC-relative displacement (`addr` and
# `bsr`), a double-word immediate (`$g_lib_val`) and a little-endian data double word (the
# `refs` initializer).
MAIN = """extern int lib_val;
int lib_fn();
int *refs[1] = {lib_val};
int main() {
    asm {
        movd @g_lib_val+4, r0
        addr g_lib_val, r1
        bsr fn_lib_fn
        movd $g_lib_val, r2
    }
    return lib_fn();
}
"""
LIB = """int pad[3];
int lib_val = 5;
int lib_fn() { return lib_val; }
"""


def disp4(value):
    return bytes([0xC0 | ((value >> 24) & 0x3F), (value >> 16) & 0xFF, (value >> 8) & 0xFF, value & 0xFF])


# No verified NS32000 emulator exists for this project, so the linked images are checked byte by
# byte against the addresses the link's own debug map reports instead of being run.
class NS32kLinkTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        BUILD.mkdir(parents=True, exist_ok=True)

    def run_rcc(self, *args):
        result = subprocess.run([str(RCC), *args], capture_output=True, text=True, cwd=BUILD)
        self.assertEqual(result.returncode, 0, result.stderr)

    def compile(self, stem, source, fmt):
        source_path = BUILD / f"{stem}.c"
        object_path = BUILD / f"{stem}.{fmt}"
        source_path.write_text(source)
        self.run_rcc("--target=ns32k", f"--format={fmt}", "--debug-map", f"--out={object_path}", str(source_path))
        return object_path

    def link(self, stem, objects):
        output = BUILD / f"{stem}.raw"
        self.run_rcc("--link", "--debug-map", "--target=ns32k", "--format=raw", f"--out={output}",
                     *[str(o) for o in objects])
        symbols = {}
        for line in (BUILD / "build" / f"{stem}.dbgmap").read_text().splitlines():
            parts = line.split()
            if parts[0] == "SYM":
                symbols[parts[2]] = int(parts[1])
        return output.read_bytes(), symbols

    def check_relocations(self, fmt, reverse):
        main_obj = self.compile(f"main_{fmt}", MAIN, fmt)
        lib_obj = self.compile(f"lib_{fmt}", LIB, fmt)
        objects = [lib_obj, main_obj] if reverse else [main_obj, lib_obj]
        image, sym = self.link(f"reloc_{fmt}_{int(reverse)}", objects)
        main, val, fn = sym["main"], sym["lib_val"], sym["lib_fn"]

        # The entry sequence at the reset address: `lprd sp, $0x100000`, then `jsr @fn_main`.
        self.assertEqual(image[0:6], bytes([0xEF, 0xA4, 0x00, 0x10, 0x00, 0x00]))
        self.assertEqual(image[6:12], bytes([0x7F, 0xAE]) + disp4(main))

        at = main + 3  # past `enter [], 0`
        self.assertEqual(image[main:at], bytes([0x82, 0x00, 0x00]))
        self.assertEqual(image[at:at + 6], bytes([0x17, 0xA8]) + disp4(val + 4), "absolute displacement")
        at += 6
        self.assertEqual(image[at:at + 6], bytes([0x67, 0xD8]) + disp4(val - at), "PC-relative addr")
        at += 6
        self.assertEqual(image[at:at + 5], bytes([0x02]) + disp4(fn - at), "PC-relative bsr")
        at += 5
        self.assertEqual(image[at:at + 6], bytes([0x97, 0xA0]) + val.to_bytes(4, "big"), "double-word immediate")
        refs = sym["refs"]
        self.assertEqual(image[refs:refs + 4], val.to_bytes(4, "little"), "data double word")
        self.assertEqual(image[val:val + 4], (5).to_bytes(4, "little"), "lib_val's initializer")

    def test_coff_relocations(self):
        self.check_relocations("coff", False)
        self.check_relocations("coff", True)

    def test_elf_relocations(self):
        self.check_relocations("elf", False)
        self.check_relocations("elf", True)

    def test_aout_relocations(self):
        self.check_relocations("aout", False)
        self.check_relocations("aout", True)

    def test_missing_symbol_is_a_link_error(self):
        main_obj = self.compile("lonely_coff", MAIN, "coff")
        result = subprocess.run([str(RCC), "--link", "--target=ns32k", "--format=raw",
                                 f"--out={BUILD / 'lonely.raw'}", str(main_obj)],
                                capture_output=True, text=True, cwd=BUILD)
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("lib_val", result.stderr + result.stdout)


if __name__ == "__main__":
    unittest.main(verbosity=2)
