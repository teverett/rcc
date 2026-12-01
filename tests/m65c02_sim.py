"""Runs a --target=65c02 --format=raw image on py65's 65C02 core and prints the 16-bit signed value
of `ac` (zero page $02/$03) once the program reaches its halt loop (a JMP to itself), WAI or STP.

py65's CMOS core (py65.devices.mpu65c02.MPU) has no BBR0-7/BBS0-7 or STP, so those opcodes are
added here with WDC W65C02S semantics.

Usage: python3 -I tests/m65c02_sim.py image.bin [base-address]
"""

import sys

from py65.devices.mpu65c02 import MPU


def make_bbr_or_bbs(bit, branch_on_zero):
    mask = 1 << bit

    def op(self):
        zp = self.ByteAt(self.pc)
        self.pc += 1
        bit_set = (self.memory[zp] & mask) != 0
        if bit_set != branch_on_zero:
            self.BranchRelAddr()
        else:
            self.pc += 1

    return op


def inst_stp(self):
    self.waiting = True


def make_mpu():
    mpu = MPU()
    # mpu.instruct holds plain functions that the dispatcher calls with the MPU as `self`.
    for bit in range(8):
        mpu.instruct[0x0F + bit * 0x10] = make_bbr_or_bbs(bit, True)
        mpu.instruct[0x8F + bit * 0x10] = make_bbr_or_bbs(bit, False)
        mpu.cycletime[0x0F + bit * 0x10] = 5
        mpu.cycletime[0x8F + bit * 0x10] = 5
    mpu.instruct[0xDB] = inst_stp
    mpu.cycletime[0xDB] = 3
    return mpu


def run(data, base=0x0600, steps=2_000_000):
    mpu = make_mpu()
    mpu.memory[base:base + len(data)] = data
    mpu.pc = base
    for _ in range(steps):
        pc_before = mpu.pc
        mpu.step()
        if mpu.pc == pc_before:
            break
    else:
        return None
    val = mpu.memory[2] | (mpu.memory[3] << 8)
    return val - 0x10000 if val >= 0x8000 else val


def main():
    with open(sys.argv[1], "rb") as f:
        data = f.read()
    base = int(sys.argv[2], 0) if len(sys.argv) > 2 else 0x0600
    result = run(data, base)
    if result is None:
        print("TIMEOUT")
        return 1
    print(result)
    return 0


if __name__ == "__main__":
    sys.exit(main())
