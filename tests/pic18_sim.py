"""Runs a --target=pic18 Intel HEX image on gpsim's PIC18F2420 model and prints main's result.

The image carries no configuration words, and an erased CONFIG2H leaves the watchdog timer enabled,
which would reset a long-running program, so what gets simulated is a copy of the image with
configuration word 2 (CONFIG2L/CONFIG2H, byte address 0x300002) set to 0x001F: WDTEN off, so the
watchdog runs only when a program sets WDTCON<SWDTEN>, with a 1:1 postscaler (about 4 ms), short
enough to wake a SLEEP; CONFIG2L stays erased. The program's startup code calls main and then spins in
`HALT: goto HALT`; main's return value is left in the `ac`
pseudo-register (file registers 0x00/0x01, low byte first). This runs the simulator for a fixed
cycle budget, long enough to reach that loop, and prints `ac` as a signed 16-bit decimal (or
unsigned with --unsigned). The PC must be parked on the halt loop, otherwise the program didn't
finish within the budget and this exits non-zero. A program may execute RESET up to twice.

Usage: python3 tests/pic18_sim.py prog.hex [--cycles N] [--unsigned] [--reg ADDR]...
"""

import argparse
import os
import re
import subprocess
import sys
import tempfile


def record(addr, rtype, data):
    body = [len(data), (addr >> 8) & 0xFF, addr & 0xFF, rtype] + list(data)
    return ":" + "".join(f"{b:02X}" for b in body) + f"{-sum(body) & 0xFF:02X}"


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("hex")
    ap.add_argument("--cycles", type=int, default=2_000_000)
    ap.add_argument("--unsigned", action="store_true")
    ap.add_argument("--reg", action="append", default=[], help="also print this file register (hex)")
    args = ap.parse_args()

    regs = [0x00, 0x01] + [int(r, 16) for r in args.reg]
    with tempfile.TemporaryDirectory() as tmp:
        image = os.path.join(tmp, "image.hex")
        with open(args.hex) as src, open(image, "w") as dst:
            records = [line.strip() for line in src if line.strip()]
            config = [record(0, 0x04, [0x00, 0x30]), record(0x0002, 0x00, [0x1F, 0x00])]
            records[len(records) - 1:len(records) - 1] = config
            dst.write("\n".join(records) + "\n")
        script = os.path.join(tmp, "run.stc")
        with open(script, "w") as f:
            f.write("processor p18f2420\n")
            f.write(f"load {image}\n")
            # gpsim stops a run at a RESET instruction, so the run is resumed: each later run stops
            # either at the main budget's breakpoint or, once past it, at a slightly later one.
            for extra in range(3):
                f.write(f"break c {args.cycles + 16 * extra}\n")
                f.write("run\n")
            for r in regs:
                f.write(f"x 0x{r:x}\n")
            f.write("quit\n")
        proc = subprocess.run(["gpsim", "-i", "-S", "disable", script], capture_output=True, text=True,
                              errors="replace", timeout=600, cwd=tmp, stdin=subprocess.DEVNULL)
    out = proc.stdout + proc.stderr

    values = {}
    for m in re.finditer(r"\[0x([0-9a-fA-F]+)\]\s*=\s*0x([0-9a-fA-F]+)", out):
        values[int(m.group(1), 16)] = int(m.group(2), 16)
    stop = re.search(r"p18f2420\s+0x([0-9a-fA-F]+)\s+0x([0-9a-fA-F]+)\s+goto\s+0x([0-9a-fA-F]+)", out)
    if not stop or int(stop.group(1), 16) != int(stop.group(3), 16) or any(r not in values for r in regs):
        print("program did not reach its halt loop within the cycle budget:\n" + out, file=sys.stderr)
        sys.exit(2)

    ac = values[0x00] | (values[0x01] << 8)
    if not args.unsigned and ac & 0x8000:
        ac -= 0x10000
    print(ac)
    for r in regs[2:]:
        print(f"0x{r:02x}={values[r]}")


if __name__ == "__main__":
    main()
