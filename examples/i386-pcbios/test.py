"""Boots build/main.img under qemu-system-i386's own BIOS, from a cold reset (no `-device
loader`, no manually-set registers - see tests/qemu_pcbios_boot_run.py's own header comment for
why this is a materially stronger check than injecting the binary directly into guest memory):
real BIOS POST runs, loads src/bootloader/i386pcbios/PcBiosBootSector.cpp from track 0/head 0/
sector 1, which reads the rest of the program via INT 13h, switches to 32-bit flat protected
mode, and jumps into main(). Once main() returns (the entry stub's own `hlt`), this reads back
the VGA text buffer at 0xB8000 over qemu's gdb stub and checks it holds "hello".

Usage: test.py MAIN_IMG MAIN_FLAT
"""
import socket
import subprocess
import sys
import os
import tempfile
import time

REG_EAX, REG_EIP = 0, 8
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
    img, flat = sys.argv[1], sys.argv[2]
    with open(flat, "rb") as f:
        data = f.read()
    assert data[15] == 0xF4, f"expected hlt (0xf4) at entry-stub offset 15, got {data[15]:#x}"
    halt_addr = 0x7E00 + 15

    sockdir = tempfile.mkdtemp(prefix="i386pcbios.", dir="/tmp")
    path = os.path.join(sockdir, "gdb")
    proc = subprocess.Popen(
        ["qemu-system-i386", "-S", "-gdb", f"unix:{path},server=on,wait=off",
         "-display", "none", "-nodefaults", "-no-reboot", "-m", "8", "-fda", img],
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
            raise RuntimeError(f"unexpected stop reply {reply!r}")
        regs = gdb.regs()
        if regs[REG_EIP] != halt_addr:
            raise RuntimeError(f"stopped at EIP={regs[REG_EIP]:#x}, expected {halt_addr:#x}")
        if regs[REG_CS] != 0x08:
            raise RuntimeError(f"CS={regs[REG_CS]:#x}, expected 0x08 (protected-mode switch didn't happen)")
        vga = gdb.read_mem(0xB8000, 10)
        printed = bytes(vga[i] for i in range(0, 10, 2)).decode("ascii")
        assert printed == "hello", f"VGA text buffer held {printed!r}, expected 'hello'"
        print("PASS - booted via real BIOS and printed 'hello' to the VGA text buffer")
    finally:
        proc.kill()
        proc.wait()
        try:
            os.unlink(path)
        except OSError:
            pass
        os.rmdir(sockdir)


if __name__ == "__main__":
    main()
