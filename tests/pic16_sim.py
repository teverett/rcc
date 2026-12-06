"""Runs a --target=pic16 Intel HEX image on gpsim's PIC16F84 model and prints main's result.

The image carries no configuration word, and an erased one leaves the watchdog timer enabled,
which would reset a long-running program, so what gets simulated is a copy of the image with
configuration word 0x3FFB (WDTE off, everything else erased). The program's startup code calls
main and then spins in `HALT: goto HALT`; main's return value is left in the `ac` pseudo-register
(file registers 0x0C/0x0D, low byte first). This runs the simulator for a fixed cycle budget, long
enough to reach that loop, and prints `ac` as a signed 16-bit decimal (or unsigned with
--unsigned). The PC must be parked on the halt loop, otherwise the program didn't finish within
the budget and this exits non-zero.

Usage: python3 tests/pic16_sim.py prog.hex [--cycles N] [--unsigned] [--reg ADDR]...
"""

import argparse
import os
import re
import subprocess
import sys
import tempfile


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("hex")
    ap.add_argument("--cycles", type=int, default=2_000_000)
    ap.add_argument("--unsigned", action="store_true")
    ap.add_argument("--reg", action="append", default=[], help="also print this file register (hex)")
    args = ap.parse_args()

    regs = [0x0C, 0x0D] + [int(r, 16) for r in args.reg]
    with tempfile.TemporaryDirectory() as tmp:
        image = os.path.join(tmp, "image.hex")
        with open(args.hex) as src, open(image, "w") as dst:
            records = [line.strip() for line in src if line.strip()]
            config = [0x02, 0x40, 0x0E, 0x00, 0xFB, 0x3F]
            records.insert(len(records) - 1, ":" + "".join(f"{b:02X}" for b in config) + f"{-sum(config) & 0xFF:02X}")
            dst.write("\n".join(records) + "\n")
        script = os.path.join(tmp, "run.stc")
        with open(script, "w") as f:
            f.write("processor p16f84\n")
            f.write(f"load {image}\n")
            f.write(f"break c {args.cycles}\n")
            f.write("run\n")
            for r in regs:
                f.write(f"x 0x{r:x}\n")
            f.write("quit\n")
        proc = subprocess.run(["gpsim", "-i", "-S", "disable", script], capture_output=True, text=True,
                              errors="replace", timeout=300, cwd=tmp)
    out = proc.stdout + proc.stderr

    values = {}
    for m in re.finditer(r"\[0x([0-9a-fA-F]+)\]\s*=\s*0x([0-9a-fA-F]+)", out):
        values[int(m.group(1), 16)] = int(m.group(2), 16)
    stop = re.search(r"p16f84\s+0x([0-9a-fA-F]+)\s+0x([0-9a-fA-F]+)\s+goto\s+0x([0-9a-fA-F]+)", out)
    if not stop or int(stop.group(1), 16) != int(stop.group(3), 16) or any(r not in values for r in regs):
        print("program did not reach its halt loop within the cycle budget:\n" + out, file=sys.stderr)
        sys.exit(2)

    ac = values[0x0C] | (values[0x0D] << 8)
    if not args.unsigned and ac & 0x8000:
        ac -= 0x10000
    print(ac)
    for r in regs[2:]:
        print(f"0x{r:02x}={values[r]}")


if __name__ == "__main__":
    main()
