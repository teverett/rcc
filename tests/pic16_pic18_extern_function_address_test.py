from pathlib import Path
import struct
import subprocess
import sys
import unittest


ROOT = Path(__file__).resolve().parents[1]
RCC = Path(sys.argv.pop(1) if len(sys.argv) > 1 else ROOT / "build/bin/rcc").resolve()
BUILD = ROOT / "build/pic16-pic18-extern-function-address-tests"

# fa/fb are only ever defined in B_SOURCE, taken as array-initializer
# elements (the dispatch-table idiom) in A_SOURCE and resolved at --link
# time - the movlwcl/movlwch cross-file relocation this test covers.
# main() never calls through the table, since PIC16 can't call through a
# function pointer; CALL_SOURCE does, for PIC18.
A_SOURCE = """
extern int fa();
extern int fb();
int table[2] = {fa, fb};
int main() {
    return 0;
}
"""
B_SOURCE = """
int fa() { return 10; }
int fb() { return 50; }
"""

# A function's address taken from within the SAME file it's defined in,
# under separate compilation: rejected on PIC16 (see PIC16Assembler.cpp's
# movlwcl/movlwch case), relocated against the label itself on PIC18.
SAME_FILE_SOURCE = """
int f() { return 1; }
int table[1] = {f};
int main() { return 0; }
"""

# PIC18 only: calls through a table of extern functions and through a
# same-file function, all under separate compilation.
CALL_SOURCE = """
extern int fa();
extern int fb();
int here() { return 3; }
int table[3] = {fa, fb, here};
int main() {
    return (table[0])() + (table[1])() * 2 + (table[2])();
}
"""


def rawToIntelHex(data):
    lines = []
    for at in range(0, len(data), 16):
        chunk = data[at:at + 16]
        body = [len(chunk), (at >> 8) & 0xFF, at & 0xFF, 0] + list(chunk)
        lines.append(":" + "".join(f"{b:02X}" for b in body) + f"{-sum(body) & 0xFF:02X}")
    lines.append(":00000001FF")
    return "\n".join(lines) + "\n"


def runPic18(raw_path):
    hex_path = raw_path.with_suffix(".hex")
    hex_path.write_text(rawToIntelHex(raw_path.read_bytes()))
    result = subprocess.run([sys.executable, str(ROOT / "tests/pic18_sim.py"), str(hex_path)],
                            capture_output=True, text=True)
    if result.returncode != 0:
        raise AssertionError(result.stdout + result.stderr)
    return int(result.stdout.split()[0])


def readCoffText(path):
    data = path.read_bytes()
    _, nsec, _, _, _, _, opthdr = struct.unpack_from("<HHIIIHH", data, 0)
    secOff = 20 + opthdr
    for _ in range(nsec):
        name = data[secOff:secOff + 8].rstrip(b"\x00").decode()
        _, _, size, scnptr = struct.unpack_from("<IIII", data, secOff + 8)
        if name == ".text":
            return data[scnptr:scnptr + size]
        secOff += 40
    raise AssertionError(".text section not found")


class PIC16PIC18ExternFunctionAddressTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        BUILD.mkdir(parents=True, exist_ok=True)
        cls.a_path = BUILD / "a.c"
        cls.b_path = BUILD / "b.c"
        cls.same_file_path = BUILD / "same_file.c"
        cls.a_path.write_text(A_SOURCE)
        cls.b_path.write_text(B_SOURCE)
        cls.same_file_path.write_text(SAME_FILE_SOURCE)
        cls.call_path = BUILD / "call.c"
        cls.call_path.write_text(CALL_SOURCE)

    def compileAndLink(self, target, first=None, tag=""):
        a_obj = BUILD / f"a{tag}_{target}.o"
        b_obj = BUILD / f"b{tag}_{target}.o"
        out = BUILD / f"out{tag}_{target}.bin"
        for src, obj in ((first or self.a_path, a_obj), (self.b_path, b_obj)):
            result = subprocess.run(
                [str(RCC), f"--target={target}", "--format=coff", f"--out={obj}", str(src)],
                capture_output=True, text=True,
            )
            self.assertEqual(result.returncode, 0, result.stderr)
        result = subprocess.run(
            [str(RCC), "--link", f"--target={target}", "--format=raw", f"--out={out}", str(a_obj), str(b_obj)],
            capture_output=True, text=True,
        )
        self.assertEqual(result.returncode, 0, result.stderr)
        return a_obj, out

    def test_pic16_compiles_and_links_extern_function_address_in_dispatch_table(self):
        self.compileAndLink("pic16")

    def test_pic18_compiles_and_links_extern_function_address_in_dispatch_table(self):
        self.compileAndLink("pic18")

    def test_pic18_calls_through_extern_and_same_file_function_addresses(self):
        # 10 + 50*2 + 3, computed on gpsim's PIC18F2420 from the linked image.
        _, out = self.compileAndLink("pic18", self.call_path, "call")
        self.assertEqual(runPic18(out), 113)

    def test_pic16_still_rejects_address_of_function_defined_in_same_file(self):
        result = subprocess.run(
            [str(RCC), "--target=pic16", "--format=coff", f"--out={BUILD / 'same16.o'}", str(self.same_file_path)],
            capture_output=True, text=True,
        )
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("defined in this same file", result.stderr)

    def test_pic18_takes_address_of_function_defined_in_same_file(self):
        obj = BUILD / "same18.o"
        result = subprocess.run(
            [str(RCC), "--target=pic18", "--format=coff", f"--out={obj}", str(self.same_file_path)],
            capture_output=True, text=True,
        )
        self.assertEqual(result.returncode, 0, result.stderr)
        out = BUILD / "same18.bin"
        result = subprocess.run(
            [str(RCC), "--link", "--target=pic18", "--format=raw", f"--out={out}", str(obj)],
            capture_output=True, text=True,
        )
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(runPic18(out), 0)


if __name__ == "__main__":
    unittest.main()
