"""Runs a flat 16-bit real-mode binary under qemu-system-i386 and prints AX.

Usage: qemu_8086_run.py IMAGE [--mode bare|dos] [--timeout SECONDS]

qemu starts paused at reset (`-S`) with its gdb stub on a unix socket, and
IMAGE is placed in guest memory by qemu's generic loader device, so no BIOS
code, boot sector or disk image is involved. Over the gdb remote protocol
this script then:

  * fills the interrupt vector table so every vector points at an `iret`
    at 0000:0500, which makes hardware timer interrupts harmless once the
    program runs `sti` (nothing has programmed the interrupt controller);
  * sets the segment registers, stack pointer and instruction pointer;
  * plants a breakpoint where the program finishes and resumes the CPU.

`bare` (the 8086/8088/i286 targets): IMAGE is loaded at linear 0x1000 with
every segment register 0 and execution starts at 0000:1000, matching
kI8086BaseAddress and the entry stub's own segment setup. The program is
finished when it reaches the `hlt` after `call fn_main` (offset 0x10 in the
entry stub I8086LinkerFactory.cpp and I8086Codegen.cpp emit), so AX is
main's return value.

`dos` (the 8086-dos/i286-dos targets): IMAGE is a `.com` file, loaded at
offset 0x100 of segment 0x1000 with CS=DS=ES=SS=0x1000 and SP=0xFFFE, the
state MS-DOS hands a `.com` program. Vector 0x21 points at a breakpoint
address, so the program is finished when it calls INT 21h; AH must be 0x4C
(terminate with return code) and AL is the exit status.

Prints `EAX=xxxxxxxx` (and, for dos, `EXIT=n`) on success, exits nonzero
with a diagnostic on failure or timeout.
"""

import argparse
import os
import socket
import subprocess
import sys
import tempfile
import time

IRET_ADDR = 0x0500
INT21_ADDR = 0x0600
BARE_BASE = 0x1000
DOS_SEGMENT = 0x1000
DOS_OFFSET = 0x100

REG_EAX, REG_ESP, REG_EIP = 0, 4, 8
REG_CS, REG_SS, REG_DS, REG_ES = 10, 11, 12, 13


class GdbError(Exception):
    pass


class Gdb:
    def __init__(self, sock):
        self.sock = sock
        self.buf = b""

    def _read_byte(self):
        while not self.buf:
            chunk = self.sock.recv(65536)
            if not chunk:
                raise GdbError("gdb stub closed the connection")
            self.buf += chunk
        b, self.buf = self.buf[:1], self.buf[1:]
        return b

    def _read_packet(self):
        while True:
            b = self._read_byte()
            if b == b"$":
                break
        data = b""
        while True:
            b = self._read_byte()
            if b == b"#":
                break
            data += b
        self._read_byte()
        self._read_byte()
        self.sock.sendall(b"+")
        return data.decode("latin-1")

    def send(self, payload):
        body = payload.encode("latin-1")
        checksum = sum(body) & 0xFF
        self.sock.sendall(b"$" + body + b"#" + b"%02x" % checksum)
        while True:
            b = self._read_byte()
            if b == b"+":
                break
            if b == b"-":
                self.sock.sendall(b"$" + body + b"#" + b"%02x" % checksum)
        return self._read_packet()

    def ok(self, payload):
        reply = self.send(payload)
        if reply != "OK":
            raise GdbError(f"{payload[:24]!r} failed: {reply!r}")

    def write_mem(self, addr, data):
        for start in range(0, len(data), 256):
            chunk = data[start:start + 256]
            self.ok(f"M{addr + start:x},{len(chunk):x}:{chunk.hex()}")

    def read_mem(self, addr, length):
        return bytes.fromhex(self.send(f"m{addr:x},{length:x}"))

    def set_reg(self, index, value):
        self.ok(f"P{index:x}={value.to_bytes(4, 'little').hex()}")

    def regs(self):
        raw = bytes.fromhex(self.send("g"))
        return [int.from_bytes(raw[i * 4:i * 4 + 4], "little") for i in range(16)]


def connect(path, deadline):
    while True:
        sock = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
        try:
            sock.connect(path)
            return sock
        except OSError:
            sock.close()
            if time.monotonic() >= deadline:
                raise
            time.sleep(0.05)


def run(image, mode, timeout):
    with open(image, "rb") as stream:
        size = len(stream.read())
    if mode == "bare":
        load = BARE_BASE
    else:
        load = DOS_SEGMENT * 16 + DOS_OFFSET
    if load + size > 0xA0000:
        raise GdbError("image does not fit in conventional memory")

    sockdir = tempfile.mkdtemp(prefix="rcc86.", dir="/tmp")
    path = os.path.join(sockdir, "gdb")
    proc = subprocess.Popen(
        ["qemu-system-i386", "-S", "-gdb", f"unix:{path},server=on,wait=off",
         "-display", "none", "-nodefaults", "-no-reboot", "-m", "1",
         "-device", f"loader,file={image},addr={load:#x},force-raw=on"],
        stdout=subprocess.DEVNULL, stderr=subprocess.PIPE)
    deadline = time.monotonic() + timeout
    try:
        sock = connect(path, deadline)
        sock.settimeout(max(0.1, deadline - time.monotonic()))
        gdb = Gdb(sock)
        ivt = bytearray()
        for vector in range(256):
            target = INT21_ADDR if (mode == "dos" and vector == 0x21) else IRET_ADDR
            ivt += target.to_bytes(2, "little") + (0).to_bytes(2, "little")
        gdb.write_mem(0, bytes(ivt))
        gdb.write_mem(IRET_ADDR, b"\xcf")
        gdb.write_mem(INT21_ADDR, b"\xf4")

        if mode == "bare":
            gdb.set_reg(REG_CS, 0)
            gdb.set_reg(REG_EIP, BARE_BASE)
            gdb.set_reg(REG_ESP, 0xFFFE)
            stop = BARE_BASE + 0x10
            if gdb.read_mem(stop, 1) != b"\xf4":
                raise GdbError(f"no hlt at {stop:#x} - IMAGE doesn't start with the 8086 entry stub")
        else:
            gdb.write_mem(DOS_SEGMENT * 16 + 0xFFFE, b"\x00\x00")
            for reg in (REG_CS, REG_SS, REG_DS, REG_ES):
                gdb.set_reg(reg, DOS_SEGMENT)
            gdb.set_reg(REG_EIP, DOS_OFFSET)
            gdb.set_reg(REG_ESP, 0xFFFE)
            stop = INT21_ADDR
        gdb.ok(f"Z0,{stop:x},1")
        reply = gdb.send("c")
        if not reply.startswith(("S", "T")):
            raise GdbError(f"unexpected stop reply {reply!r}")
        regs = gdb.regs()
        eip_linear = regs[REG_CS] * 16 + regs[REG_EIP]
        if eip_linear != stop:
            raise GdbError(f"stopped at {eip_linear:#x}, expected {stop:#x}")
        eax = regs[REG_EAX]
        print(f"EAX={eax:08x}")
        if mode == "dos":
            if (eax >> 8) & 0xFF != 0x4C:
                raise GdbError(f"INT 21h called with AH={(eax >> 8) & 0xFF:#04x}, not 0x4C (terminate)")
            print(f"EXIT={eax & 0xFF}")
        return 0
    finally:
        proc.kill()
        proc.wait()
        try:
            os.unlink(path)
        except OSError:
            pass
        os.rmdir(sockdir)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("image")
    parser.add_argument("--mode", choices=("bare", "dos"), default="bare")
    parser.add_argument("--timeout", type=float, default=30.0)
    args = parser.parse_args()
    try:
        return run(args.image, args.mode, args.timeout)
    except (OSError, GdbError, socket.timeout) as error:
        print(f"qemu_8086_run: {error}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
