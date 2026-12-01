from pathlib import Path
import subprocess
import sys
import unittest


ROOT = Path(__file__).resolve().parents[1]
RCC = Path(sys.argv.pop(1) if len(sys.argv) > 1 else ROOT / "build/bin/rcc").resolve()
BUILD = ROOT / "build/i8086-link-tests"
RUN = ROOT / "tests/qemu_8086_run.py"


# Separately compiled 8086 objects linked with `--link --format=raw` and run under
# qemu-system-i386 (tests/qemu_8086_run.py). Covers relocations that carry an addend into
# another object (absolute and call-relative), uninitialized globals defined in an object
# without `main`, and `long` values crossing object boundaries.
class I8086LinkTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        BUILD.mkdir(parents=True, exist_ok=True)

    def compile(self, stem, source, target="8086"):
        source_path = BUILD / f"{stem}.c"
        object_path = BUILD / f"{stem}.o"
        source_path.write_text(source)
        result = subprocess.run(
            [str(RCC), f"--target={target}", "--format=coff", f"--out={object_path}", str(source_path)],
            capture_output=True, text=True,
        )
        self.assertEqual(result.returncode, 0, result.stderr)
        return object_path

    def link_and_run(self, stem, sources, target="8086"):
        objects = [self.compile(f"{stem}_{i}", src, target) for i, src in enumerate(sources)]
        output = BUILD / f"{stem}.raw"
        result = subprocess.run(
            [str(RCC), "--link", f"--target={target}", "--format=raw", f"--out={output}"] + [str(o) for o in objects],
            capture_output=True, text=True,
        )
        self.assertEqual(result.returncode, 0, result.stderr)
        mode = "dos" if target.endswith("-dos") else "bare"
        run = subprocess.run([sys.executable, "-I", str(RUN), "--mode", mode, str(output)],
                             capture_output=True, text=True)
        self.assertEqual(run.returncode, 0, run.stderr)
        if mode == "dos":
            return int(run.stdout.split("EXIT=")[1].split()[0])
        ax = int(run.stdout.split("EAX=")[1].split()[0], 16) & 0xFFFF
        return ax - 0x10000 if ax >= 0x8000 else ax

    def test_call_into_another_object_keeps_its_addend(self):
        # `call b_target+5` skips b_target's first 5-byte `add word [g_hits], 100`.
        lib = ("int hits;\nint helper() {\n#if defined(__8086__)\n    asm {\n        jmp b_after\n"
               "    b_target:\n        add word [g_hits], 100\n        add word [g_hits], 42\n        ret\n"
               "    b_after:\n    }\n#endif\n    return 0;\n}\n")
        main = ("extern int hits;\nint main() {\n#if defined(__8086__)\n    asm {\n        call b_target+5\n"
                "    }\n#endif\n    return hits;\n}\n")
        self.assertEqual(self.link_and_run("call_addend", [main, lib]), 42)

    def test_absolute_reference_into_another_object_keeps_its_addend(self):
        lib = "int table[4] = {10, 20, 30, 40};\n"
        main = ("extern int table[4];\nint main() {\n    int v;\n#if defined(__8086__)\n    asm {\n"
                "        mov bx, g_table+4\n        mov ax, [bx]\n        add ax, [g_table+6]\n"
                "        mov [g_table], ax\n    }\n#endif\n    v = table[0];\n    return v;\n}\n")
        self.assertEqual(self.link_and_run("abs_addend", [main, lib]), 70)

    def test_uninitialized_globals_in_an_object_without_main(self):
        lib = ("int counter;\nint zeros[16];\nvoid bump() {\n    counter = counter + 1;\n}\n"
               "int zero_sum() {\n    int i;\n    int s;\n    s = 0;\n    for (i = 0; i < 16; i++) s = s + zeros[i];\n"
               "    return s;\n}\n")
        main = ("extern int counter;\nvoid bump();\nint zero_sum();\nint main() {\n    bump();\n    bump();\n"
                "    return counter * 10 + zero_sum();\n}\n")
        self.assertEqual(self.link_and_run("uninit", [main, lib]), 20)

    def test_long_arguments_and_results_across_objects(self):
        lib = ("long mix(long a, long b) {\n    return a * 3 - b / 7;\n}\n"
               "long shifted(long a) {\n    return a >> 4;\n}\n")
        main = ("long mix(long a, long b);\nlong shifted(long a);\nint main() {\n"
                "    long r;\n    r = mix(100000, 700000) + shifted(0x123450L);\n"
                "    return r == 300000 - 100000 + 0x12345;\n}\n")
        self.assertEqual(self.link_and_run("long_args", [main, lib]), 1)

    def test_dos_link_exit_status_is_mains_return_value(self):
        lib = "int helper(int x) {\n    return x * 7;\n}\n"
        main = "int helper(int x);\nint main() {\n    return helper(6);\n}\n"
        self.assertEqual(self.link_and_run("dos_exit", [main, lib], "8086-dos"), 42)
        self.assertEqual(self.link_and_run("dos_exit_286", [main, lib], "i286-dos"), 42)


if __name__ == "__main__":
    unittest.main()
