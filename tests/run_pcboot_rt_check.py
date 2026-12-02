"""Boots IMAGE under qemu-system-i386's own BIOS (same technique as qemu_pcbios_boot_run.py),
stops at HALT_ADDR, and evaluates CHECKER (a Python boolean expression with `vga` bound to the
first 512 bytes of the VGA text buffer at 0xB8000) - used by run_pcboot_rt_tests.sh to verify
src/rt/pcboot/'s actual effect on real emulated VGA memory, not just that it compiled.

Usage: run_pcboot_rt_check.py IMAGE HALT_ADDR CHECKER
"""
import os
import socket
import subprocess
import sys
import tempfile
import time

REG_EIP = 8
REG_CS = 10


class Gdb:
    def __init__(self, sock):
        self.sock = sock
        self.buf = b""

    def _read_byte(self):
        while not self.buf:
            chunk = self.sock.recv(65536)
            if not chunk:
                raise RuntimeError("gdb stub closed the connection")
            self.buf += chunk
        b, self.buf = self.buf[:1], self.buf[1:]
        return b

    def _read_packet(self):
        while True:
            if self._read_byte() == b"$":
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
            raise RuntimeError(f"{payload[:24]!r} failed: {reply!r}")

    def regs(self):
        raw = bytes.fromhex(self.send("g"))
        return [int.from_bytes(raw[i * 4:i * 4 + 4], "little") for i in range(16)]

    def read_mem(self, addr, length):
        return bytes.fromhex(self.send(f"m{addr:x},{length:x}"))


def main():
    image, halt_addr_arg, checker = sys.argv[1], sys.argv[2], sys.argv[3]
    halt_addr = int(halt_addr_arg, 0)

    sockdir = tempfile.mkdtemp(prefix="pcbootrt.", dir="/tmp")
    path = os.path.join(sockdir, "gdb")
    proc = subprocess.Popen(
        ["qemu-system-i386", "-S", "-gdb", f"unix:{path},server=on,wait=off",
         "-display", "none", "-nodefaults", "-no-reboot", "-m", "8", "-fda", image],
        stdout=subprocess.DEVNULL, stderr=subprocess.PIPE)
    deadline = time.monotonic() + 40
    try:
        while True:
            sock = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
            try:
                sock.connect(path)
                break
            except OSError:
                sock.close()
                if time.monotonic() >= deadline:
                    raise
                time.sleep(0.05)
        sock.settimeout(max(0.1, deadline - time.monotonic()))
        gdb = Gdb(sock)
        gdb.ok(f"Z0,{halt_addr:x},1")
        reply = gdb.send("c")
        if not reply.startswith(("S", "T")):
            print(f"unexpected stop reply {reply!r}", file=sys.stderr)
            return 1
        regs = gdb.regs()
        if regs[REG_EIP] != halt_addr:
            print(f"stopped at EIP={regs[REG_EIP]:#x}, expected {halt_addr:#x}", file=sys.stderr)
            return 1
        if regs[REG_CS] != 0x08:
            print(f"CS={regs[REG_CS]:#x}, expected 0x08", file=sys.stderr)
            return 1
        vga = gdb.read_mem(0xB8000, 512)
        if not eval(checker, {"vga": vga}):
            print(f"checker failed: {checker!r} against vga={vga[:16]!r}...", file=sys.stderr)
            return 1
        return 0
    finally:
        proc.kill()
        proc.wait()
        try:
            os.unlink(path)
        except OSError:
            pass
        os.rmdir(sockdir)


if __name__ == "__main__":
    sys.exit(main())
