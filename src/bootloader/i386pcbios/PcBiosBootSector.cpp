#include "PcBiosBootSector.h"

#include <sstream>
#include <stdexcept>

#include "codegen/x86_8086/I8086Assembler.h"

namespace rcc {

namespace {
constexpr uint32_t kMinSectors = 1;
constexpr uint32_t kMaxSectors = 17;  // track 0, head 0, physical sectors 2..18 (v1 scope)
constexpr uint32_t kMaxEntryAddress = 0xFFFF;
}  // namespace

// ---------------------------------------------------------------------------------------------
// DS/ES/SS are reloaded with the flat data selector (0x10) *before* the far jump into the
// payload, not after: the payload itself is assembled by I386Assembler.cpp's 32-bit dialect,
// which assumes every segment register is already flat when it starts running (true for the
// existing Multiboot entry point, which GRUB/`-kernel` set up before jumping in). This boot
// sector is still running under a 16-bit-default code segment right up to the far jump - the
// I8086Assembler 16-bit dialect used here has no 0x66 operand-size-override prefix, so any
// instruction executed after CS switches to the 32-bit-default code selector would assemble
// with the wrong operand width. Reloading the segments first and then jumping straight into the
// payload, with no instructions in between, avoids ever running 16-bit-dialect code under a
// 32-bit-default CS.
// ---------------------------------------------------------------------------------------------
std::vector<uint8_t> buildPcBiosBootSector(uint32_t entryAddress, uint32_t sectorCount) {
    if (sectorCount < kMinSectors || sectorCount > kMaxSectors) {
        throw std::runtime_error("buildPcBiosBootSector: sectorCount " + std::to_string(sectorCount) +
                                  " is outside [1,17]");
    }
    if (entryAddress > kMaxEntryAddress) {
        throw std::runtime_error("buildPcBiosBootSector: entryAddress " + std::to_string(entryAddress) +
                                  " does not fit in 16 bits");
    }

    // AH=0x02 (INT 13h read sectors) with AL=sectorCount packed into one 16-bit `mov ax, imm`
    // immediate - the assembler's own expr grammar has no bitwise-or operator, so the combined
    // value is computed here instead of written as "(0x0200 | SECTORCOUNT)" in the asm text.
    uint32_t readAx = 0x0200 | sectorCount;

    std::ostringstream a;
    a << "org 0x7c00\n"
         "_start:\n"
         "    cli\n"
         "    xor ax, ax\n"
         "    mov ds, ax\n"
         "    mov es, ax\n"
         "    mov ss, ax\n"
         "    mov sp, 0x7c00\n"
         "    mov [bootdrive], dl\n"
         "    sti\n"
         "    mov ax, "
      << readAx
      << "\n"
         "    mov cx, 0x0002\n"
         "    mov dx, 0x0000\n"
         "    mov dl, [bootdrive]\n"
         "    mov bx, "
      << entryAddress
      << "\n"
         "    int 0x13\n"
         "    jnc load_ok\n"
         "    mov dl, [bootdrive]\n"
         "    mov ah, 0\n"
         "    int 0x13\n"
         "    mov ax, "
      << readAx
      << "\n"
         "    mov cx, 0x0002\n"
         "    mov dx, 0x0000\n"
         "    mov dl, [bootdrive]\n"
         "    mov bx, "
      << entryAddress
      << "\n"
         "    int 0x13\n"
         "    jc boot_fail\n"
         "load_ok:\n"
         "    cli\n"
         "    lgdt [gdt_ptr]\n"
         "    mov ax, 1\n"
         "    lmsw ax\n"
         "    mov ax, 0x10\n"
         "    mov ds, ax\n"
         "    mov es, ax\n"
         "    mov ss, ax\n"
         "    jmp 0x0008:"
      << entryAddress
      << "\n"
         "boot_fail:\n"
         "    hlt\n"
         "    jmp boot_fail\n"
         "gdt:\n"
         "    dw 0, 0, 0, 0\n"
         "    dw 0xFFFF, 0x0000, 0x9A00, 0x00CF\n"
         "    dw 0xFFFF, 0x0000, 0x9200, 0x00CF\n"
         "gdt_ptr:\n"
         "    dw 23\n"
         "    dw gdt, 0\n"
         "bootdrive:\n"
         "    db 0\n"
         "times (510-($-$$)) db 0\n"
         "    db 0x55, 0xAA\n";

    std::vector<uint8_t> bytes;
    {
        std::string assembled = assembleI286(a.str(), I8086OutputFormat::Bin);
        bytes.assign(assembled.begin(), assembled.end());
    }
    if (bytes.size() != 512) {
        throw std::runtime_error("buildPcBiosBootSector: generated boot sector is " +
                                  std::to_string(bytes.size()) + " bytes, not the required 512");
    }
    return bytes;
}

}  // namespace rcc
