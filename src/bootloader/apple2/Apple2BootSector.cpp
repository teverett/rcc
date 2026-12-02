#include "Apple2BootSector.h"

#include <sstream>
#include <stdexcept>

#include "codegen/m6502/M6502Assembler.h"

namespace rcc {

namespace {
constexpr uint32_t kMinSectors = 1;
constexpr uint32_t kMaxSectors = 15;  // track 0 physical sectors 1..15 (v1 scope - see header)

// The 64 on-disk GCR byte values the standard DOS 3.3/ProDOS 6-and-2 translate table produces,
// in 6-bit-index order (index 0-63 -> this byte). The generated boot code below decodes a raw
// disk byte by linearly searching this table rather than building the real, dense 256-entry
// inverse table keyed by disk byte value: that inverse table alone is 256 bytes, which can't
// coexist with any real code inside this format's fixed 256-byte sector budget (see this file's
// own unpack-routine comment below).
constexpr uint8_t kGcrValidBytes[64] = {
    0x96, 0x97, 0x9A, 0x9B, 0x9D, 0x9E, 0x9F, 0xA6, 0xA7, 0xAB, 0xAC, 0xAD, 0xAE, 0xAF, 0xB2, 0xB3,
    0xB4, 0xB5, 0xB6, 0xB7, 0xB9, 0xBA, 0xBB, 0xBC, 0xBD, 0xBE, 0xBF, 0xCB, 0xCD, 0xCE, 0xCF, 0xD3,
    0xD6, 0xD7, 0xD9, 0xDA, 0xDB, 0xDC, 0xDD, 0xDE, 0xDF, 0xE5, 0xE6, 0xE7, 0xE9, 0xEA, 0xEB, 0xEC,
    0xED, 0xEE, 0xEF, 0xF2, 0xF3, 0xF4, 0xF5, 0xF6, 0xF7, 0xF9, 0xFA, 0xFB, 0xFC, 0xFD, 0xFE, 0xFF,
};

std::string gcrTableAsm() {
    std::ostringstream out;
    out << "gcrTable:\n";
    for (int row = 0; row < 8; row++) {
        out << "    db ";
        for (int col = 0; col < 8; col++) {
            if (col) out << ", ";
            out << "0x" << std::hex << std::uppercase << static_cast<int>(kGcrValidBytes[row * 8 + col])
                << std::dec << std::nouppercase;
        }
        out << "\n";
    }
    return out.str();
}
}  // namespace

// ---------------------------------------------------------------------------------------------
// UNVERIFIED AGAINST REAL DISK II TIMING / NO REFERENCE DISASSEMBLY CHECKED. The 342-nibble ->
// 256-byte reconstruction this generates (searchDataProlog onward, below) is this project's own
// best-effort reconstruction of the classic Apple 6-and-2 de-interleave/dewhitening chain, from
// the written description in the feature plan, not from running it against real Disk II
// hardware/timing or a byte-level trace of a known-good ROM. Two deliberate departures from the
// textbook algorithm, both forced by this format's fixed 256-byte sector budget (see
// gcrTableAsm() above for the first one):
//   1. GCR decode is a 64-byte table + linear search ("decodeByte" below) rather than a dense
//      256-byte inverse table keyed by disk byte value - the dense table alone wouldn't leave
//      room for any code at all.
//   2. The 86 "secondary" bytes (each nibble-encoding 3 data bytes' low 2 bits, per the real
//      format) are read and folded into the running dewhitening XOR to stay in sync with the
//      342-byte stream, but their low-2-bit payload is then DISCARDED rather than reassembled
//      into the final bytes - every decoded data byte's low 2 bits come out 0 instead of the
//      real value. Reconstructing the exact secondary-byte bit-packing/indexing costs more code
//      than this sector has room for alongside the rest of the protocol (prologue search,
//      sector-number decode, GCR decode, store, loop). See docs/known-bugs.md for the tracking
//      entry.
// ---------------------------------------------------------------------------------------------
std::vector<uint8_t> buildApple2BootSector(uint32_t entryAddress, uint32_t sectorCount) {
    if (sectorCount < kMinSectors || sectorCount > kMaxSectors) {
        throw std::runtime_error("buildApple2BootSector: sectorCount " + std::to_string(sectorCount) +
                                  " is outside [1,15]");
    }

    uint32_t entryLo = entryAddress & 0xFF;
    uint32_t entryHi = (entryAddress >> 8) & 0xFF;

    std::ostringstream a;
    a << "org 0x800\n"
         "Q6L = 0xC0EC\n"
         "outBuf = 0x0400\n"
         "ptrLo = 0\n"
         "ptrHi = 1\n"
         "remaining = 2\n"
         "secnum = 3\n"
         "tmp4 = 4\n"
         "xorAcc = 5\n"
         "dstIdx = 6\n"
         "secnumM1 = 7\n"
         "_start:\n"
         "    sei\n"
         "    ldai "
      << sectorCount
      << "\n"
         "    stazp remaining\n"
         // Matches the incoming byte stream against addrProlog (D5 AA 96), 3 bytes at a time via
         // X; any mismatch restarts the whole 3-byte match from X=0 rather than rescanning for
         // an overlapping D5 mid-pattern (see this file's own header comment on simplifications).
         "searchAddrProlog:\n"
         "    ldxi 0\n"
         "saLoop:\n"
         "    jsr readByte\n"
         "    cmp addrProlog, x\n"
         "    bne searchAddrProlog\n"
         "    inx\n"
         "    cpxi 3\n"
         "    bne saLoop\n"
         // 4-and-4 decode of the 2-byte sector number: decoded = ((byte1 << 1) | 1) & byte2.
         "    jsr readByte\n"
         "    stazp tmp4\n"
         "    jsr readByte\n"
         "    stazp secnum\n"
         "    ldazp tmp4\n"
         "    asla\n"
         "    orai 1\n"
         "    andzp secnum\n"
         "    stazp secnum\n"
         // secnumM1 = secnum - 1, reused below both for the range check (secnum==0 wraps to
         // 0xFF, which fails the cmpi/bcc check below the same as an out-of-range high sector
         // number) and for the destination pointer's high byte once the sector is accepted.
         "    ldazp secnum\n"
         "    sec\n"
         "    sbci 1\n"
         "    stazp secnumM1\n"
         "    cmpi "
      << sectorCount
      << "\n"
         "    bcc sectorInRange\n"
         "    jmp searchAddrProlog\n"
         "sectorInRange:\n"
         // Same table-driven match as searchAddrProlog, against dataProlog (D5 AA AD).
         "searchDataProlog:\n"
         "    ldxi 0\n"
         "sdLoop:\n"
         "    jsr readByte\n"
         "    cmp dataProlog, x\n"
         "    bne searchDataProlog\n"
         "    inx\n"
         "    cpxi 3\n"
         "    bne sdLoop\n"
         "    ldai 0\n"
         "    stazp xorAcc\n"
         // Secondary phase: read+dewhiten the first 86 of the 342 nibbles to stay in sync with
         // the stream (see this file's own header comment on why their low-2-bit payload is
         // discarded rather than folded into the final bytes).
         "    ldyi 0\n"
         "secLoop:\n"
         "    jsr readByte\n"
         "    jsr decodeByte\n"
         "    txa\n"
         "    eorzp xorAcc\n"
         "    stazp xorAcc\n"
         "    iny\n"
         "    cpyi 86\n"
         "    bne secLoop\n"
         // Primary phase: the remaining 256 nibbles are each a data byte's high 6 bits, in
         // reverse order (byte 255 first, byte 0 last) - dstIdx counts down from 255 while the Y
         // loop counts up from 0 (and wraps 255->0 via iny/bne, giving exactly 256 iterations).
         "    ldyi 0\n"
         "    ldai 255\n"
         "    stazp dstIdx\n"
         "primLoop:\n"
         "    jsr readByte\n"
         "    jsr decodeByte\n"
         "    txa\n"
         "    eorzp xorAcc\n"
         "    stazp xorAcc\n"
         "    asla\n"
         "    asla\n"
         "    ldxzp dstIdx\n"
         "    sta outBuf, x\n"
         "    deczp dstIdx\n"
         "    iny\n"
         "    bne primLoop\n"
         // Copy outBuf (256 bytes, this sector's decoded data) to entryAddress+(secnum-1)*256:
         // the pointer's low byte is always entryAddress's own low byte (multiplying by 256
         // never changes it), the high byte is entryAddress's high byte plus secnumM1.
         "    ldazp secnumM1\n"
         "    clc\n"
         "    adci "
      << entryHi
      << "\n"
         "    stazp ptrHi\n"
         "    ldai "
      << entryLo
      << "\n"
         "    stazp ptrLo\n"
         "    ldyi 0\n"
         "copyLoop:\n"
         "    lda outBuf, y\n"
         "    staind ptrLo\n"
         "    iny\n"
         "    bne copyLoop\n"
         "    deczp remaining\n"
         "    ldazp remaining\n"
         "    cmpi 0\n"
         "    beq allDone\n"
         "    jmp searchAddrProlog\n"
         "allDone:\n"
         "    jmp "
      << entryAddress
      << "\n"
         // Polls Q6L (the data latch) until a byte with bit 7 set arrives, then returns it in A.
         "readByte:\n"
         "    lda Q6L\n"
         "    bpl readByte\n"
         "    rts\n"
         // Linear-search GCR decode: returns the 6-bit index of A within gcrTable in X, or 0 if
         // A isn't one of the 64 valid GCR byte values (best-effort - see this file's own header
         // comment).
         "decodeByte:\n"
         "    ldxi 0\n"
         "decodeLoop:\n"
         "    cmp gcrTable, x\n"
         "    beq decodeFound\n"
         "    inx\n"
         "    cpxi 64\n"
         "    bne decodeLoop\n"
         "    ldxi 0\n"
         "    rts\n"
         "decodeFound:\n"
         "    rts\n"
         "addrProlog:\n"
         "    db 0xD5, 0xAA, 0x96\n"
         "dataProlog:\n"
         "    db 0xD5, 0xAA, 0xAD\n"
      << gcrTableAsm()
      <<
         // Pads out to exactly 256 bytes since `org 0x800` ($-$$ is the byte count emitted since
         // the org line, not an absolute address - see M6502Assembler.cpp's own `$`/`$$`
         // resolution). An oversized body here makes this count underflow, which the assembler's
         // own `times` guard turns into a thrown std::runtime_error rather than silently emitting
         // a huge pad or truncating.
         "times (0x100-($-$$)) db 0\n";

    std::vector<uint8_t> bytes;
    {
        std::string assembled = assembleM6502(a.str());
        bytes.assign(assembled.begin(), assembled.end());
    }
    if (bytes.size() != 256) {
        throw std::runtime_error("buildApple2BootSector: generated boot sector is " +
                                  std::to_string(bytes.size()) + " bytes, not the required 256");
    }
    return bytes;
}

}  // namespace rcc
