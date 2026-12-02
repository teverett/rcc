"""Boots a --target=i386-pcbios --format=img floppy image under qemu-system-i386's own
BIOS, from a cold reset - no `-device loader`, no manually-set registers (unlike
qemu_8086_run.py's `bare`/`dos` modes, which inject an image straight into guest memory and
skip real BIOS entirely).

Usage: qemu_pcbios_boot_run.py IMAGE --halt-addr ADDR [--timeout SECONDS]

qemu starts paused at reset (`-S`) with its gdb stub on a unix socket and IMAGE mounted as a
virtual floppy (`-fda`), so real BIOS POST runs first, loads the boot sector from the image at
track 0/head 0/sector 1, and only that boot sector's own INT 13h/protected-mode/far-jump
sequence (PcBiosBootSector.cpp) gets the CPU the rest of the way to ADDR - the halt address of
the linked program's own entry stub (I386LinkerFactory.cpp's `pcBiosEntryAsm()`), passed in by
the caller rather than guessed here. Once stopped there, CS/EIP/EAX are read back over the gdb
remote protocol (same packet framing as qemu_8086_run.py's `Gdb` class).

Prints `CS=xxxx EAX=xxxxxxxx` on success, exits nonzero with a diagnostic on failure or timeout.
"""

import argparse
import os
import socket
import subprocess
import sys
import tempfile
import time

REG_EAX, REG_EIP = 0, 8
REG_CS = 10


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


def run(image, halt_addr, timeout):
    sockdir = tempfile.mkdtemp(prefix="rccpcbios.", dir="/tmp")
    path = os.path.join(sockdir, "gdb")
    proc = subprocess.Popen(
        ["qemu-system-i386", "-S", "-gdb", f"unix:{path},server=on,wait=off",
         "-display", "none", "-nodefaults", "-no-reboot", "-m", "8",
         "-fda", image],
        stdout=subprocess.DEVNULL, stderr=subprocess.PIPE)
    deadline = time.monotonic() + timeout
    try:
        sock = connect(path, deadline)
        sock.settimeout(max(0.1, deadline - time.monotonic()))
        gdb = Gdb(sock)

        gdb.ok(f"Z0,{halt_addr:x},1")
        reply = gdb.send("c")
        if not reply.startswith(("S", "T")):
            raise GdbError(f"unexpected stop reply {reply!r}")
        regs = gdb.regs()
        if regs[REG_EIP] != halt_addr:
            raise GdbError(f"stopped at EIP={regs[REG_EIP]:#x}, expected {halt_addr:#x}")
        cs = regs[REG_CS]
        eax = regs[REG_EAX]
        print(f"CS={cs:04x} EAX={eax:08x}")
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
    parser.add_argument("--halt-addr", required=True, help="expected final EIP, decimal or 0x-hex")
    parser.add_argument("--timeout", type=float, default=30.0)
    args = parser.parse_args()
    halt_addr = int(args.halt_addr, 0)
    try:
        return run(args.image, halt_addr, args.timeout)
    except (OSError, GdbError, socket.timeout) as error:
        print(f"qemu_pcbios_boot_run: {error}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
