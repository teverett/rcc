# esp8266

A minimal freestanding program for the ESP8266 (Xtensa LX106, call0 ABI), printing a message
through UART0 and driving GPIO2 high, using `src/rt/esp8266/esp8266.h`'s register-level runtime
(no SDK, no Wi-Fi - see that header's own comment for what's deliberately out of scope).

`make` builds and links `main.img` via `--platform=esp8266-esp8266img` - a real esptool.py
firmware image (magic byte, one IRAM segment, checksum). There's no usable ESP8266/Xtensa-LX106
emulator available to this project (QEMU's own `xtensa` target ships only the windowed
`dc232b`/`de212` configs, not this core's non-windowed `dc233c`/`lx106` one - see
`docs/known-bugs.md`), so `make test` only confirms the compile-then-link pipeline succeeds and
produces a non-empty image; flashing it to real hardware would use `esptool.py write_flash
0x00000 build/main.img`.
