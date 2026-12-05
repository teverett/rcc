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
// Byte 0 of this sector is NOT part of the executable code below - it's consumed by the real
// Autostart ROM's own disk-boot routine ($C600-$C6FF, chip 341-0027-a) before this code ever
// runs. Disassembled directly off the real ROM bytes this session (py65, cross-checked against
// Worth & Lechner's "Beneath Apple DOS" and Sather's "Understanding the Apple II"): that ROM
// reads track 0/sector 0 to $0800 itself, then increments its own sector counter and compares it
// against *the byte sitting at $0800* to decide whether to keep reading more sequential sectors
// (to $0900, $0A00, ...) before finally jumping to $0801 - not $0800. A boot sector whose first
// real instruction (here, `sei`, opcode 0x78 = 120) sits at offset 0 gets read by the ROM as "load
// 120 sectors", which don't exist on a 16-sector track, hanging the real ROM forever before this
// code ever runs - confirmed by tracing CPU PC in MAME, which never once reached $0800+. Byte 0 is
// therefore reserved for that count (sectorCount + 1, the +1 counting this sector itself), and the
// real code below is assembled to run from $0801, one byte short of the sector's own 256-byte
// budget - see buildApple2BootSector()'s own prepended-byte logic at the bottom of this file.
//
// UNVERIFIED AGAINST REAL DISK II TIMING for everything past that: the 342-nibble -> 256-byte
// reconstruction this generates (searchDataProlog onward, below) is this project's own best-effort
// reconstruction of the classic Apple 6-and-2 de-interleave/dewhitening chain, from the written
// description in the feature plan, not from running it against real Disk II hardware/timing. Two
// deliberate departures from the textbook algorithm, both forced by this format's budget (see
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
    a << "org 0x801\n"  // byte 0 ($0800) is the real ROM's own sector-count prefix - see this
                        // file's own header comment - not part of this assembled code at all.
         "Q6L = 0xC0EC\n"
         "outBuf = 0x0400\n"
         "ptrLo = 0\n"
         "ptrHi = 1\n"
         "remaining = 2\n"
         "secnum = 3\n"
         "tmp4 = 4\n"
         "xorAcc = 5\n"
         "secnumM1 = 7\n"
         "seenTable = 8\n"  // 15 bytes (zp 8..22), one flag per sector slot - see clearSeen below
         "_start:\n"
         "    sei\n"
         "    ldai "
      << sectorCount
      << "\n"
         "    stazp remaining\n"
         // Zeroes seenTable[0..14] - tracks which of the sectorCount sector slots have already
         // been accepted (see the already-seen check below, right after the range check), since
         // nothing else here remembers that. Without it, "remaining" is a bare countdown that's
         // satisfied just as well by re-accepting the same already-read sector over and over as
         // by reading a genuinely new one each time - confirmed this session via a MAME memory
         // tap: with this check absent, only 2 of 15 sector destinations ever received real data,
         // the rest sitting at their power-on RAM pattern, because this boot sector's own
         // search+decode+copy pass for one sector took longer than the gap to the next *new*
         // physical sector passing under the head, so by the time it looked again the disk had
         // already rotated back around to one it had just read.
         "    ldai 0\n"
         "    ldxi 15\n"
         "clearSeen:\n"
         "    dex\n"
         "    stazp seenTable, x\n"
         "    bne clearSeen\n"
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
         // The real GCR address field is 4 fields, each 4-and-4 encoded as 2 bytes, in this
         // order: volume, track, sector, checksum (confirmed against MAME's own encoder,
         // src/lib/formats/ap2_dsk.cpp's a2_16sect_format::load(), fetched and read verbatim
         // this session) - not just a bare 2-byte sector number right after the prolog. Skip
         // volume and track (4 bytes - this boot sector only ever reads track 0, so track's own
         // value is never checked) before decoding the sector number; the checksum's own 2 bytes
         // need no explicit skip, since the data-prolog scan below already discards any bytes
         // that aren't D5 regardless of what they are. Without this skip, the two bytes actually
         // read here were the volume field (always 0xFE on a real disk, confirmed same source)
         // decoding to a bogus "sector" that never passes the range check below, so every sector
         // search restarted forever without this boot sector ever reaching the data field -
         // confirmed this session via a MAME memory-read tap on the real Q6L data latch.
         "    ldxi 4\n"
         "skipVolTrack:\n"
         "    jsr readByte\n"
         "    dex\n"
         "    bne skipVolTrack\n"
         // 4-and-4 decode of the 2-byte sector number: decoded = ((byte1 << 1) | 1) & byte2.
         // byte1's own transform (<<1 | 1) is computed before byte2 is even read, rather than
         // storing byte1 raw and reloading it afterward - tmp4 holds that partial result across
         // the second readByte call instead of the raw first byte.
         "    jsr readByte\n"
         "    asla\n"
         "    orai 1\n"
         "    stazp tmp4\n"
         "    jsr readByte\n"
         "    andzp tmp4\n"
         "    stazp secnum\n"
         // secnumM1 = secnum - 1, reused below both for the range check (secnum==0 wraps to
         // 0xFF, which fails the cmpi/bcc check below the same as an out-of-range high sector
         // number) and for the destination pointer's high byte once the sector is accepted. `tax`
         // right after computing it keeps X in sync for the already-seen check below, instead of
         // reloading X from zero page there - secnumM1 is still stored too, for the destination
         // pointer computation much further down (and past readByte/decodeByte calls that clobber
         // X with the GCR decode's own result).
         "    ldazp secnum\n"
         "    sec\n"
         "    sbci 1\n"
         "    stazp secnumM1\n"
         "    tax\n"
         "    cmpi "
      << sectorCount
      << "\n"
         "    bcs backToSearch\n"
         // Already read this physical sector in an earlier pass (see clearSeen above)? Skip it
         // without touching remaining, and go back to searching rather than re-copying the same
         // data into the same destination again. Falls through into the shared
         // "jmp searchAddrProlog" below on either an out-of-range sector number (bcs above) or an
         // already-seen one (beq below not taken) - one shared jmp instead of two separate ones.
         "    ldazp seenTable, x\n"
         "    beq notSeenYet\n"
         "backToSearch:\n"
         "    jmp searchAddrProlog\n"
         "notSeenYet:\n"
         "    ldai 1\n"
         "    stazp seenTable, x\n"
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
         "    ldyi 86\n"
         "secLoop:\n"
         "    jsr readByte\n"
         "    jsr decodeByte\n"
         "    txa\n"
         "    eorzp xorAcc\n"
         "    stazp xorAcc\n"
         "    dey\n"
         "    bne secLoop\n"
         // Primary phase: the remaining 256 nibbles are each a data byte's high 6 bits, in
         // forward order (byte 0 first, byte 255 last). Y alone drives both the loop count and
         // the outBuf index (wraps 255->0 via iny/bne, giving exactly 256 iterations and landing
         // each decoded byte at outBuf+Y directly) - no separate index counter needed, since Y
         // already advances in exact lockstep with it; decodeByte's own return value lives in X,
         // never touching Y. Confirmed against MAME's own real encoder
         // (src/lib/formats/ap2_dsk.cpp's a2_16sect_format::load(): `nval = sdata[i - 0x56] >> 2`
         // for i=0x56..0x155, i.e. primary nibble k corresponds to data byte k directly,
         // ascending) - every real/accurate Apple II GCR encoder (not just MAME's) uses this same
         // forward order, since it's the actual historical DOS 3.3/ProDOS 6-and-2 standard; this
         // file previously decoded in reverse, which doesn't fail any GCR/checksum check (so the
         // boot sector still "succeeded" procedurally) but silently wrote every decoded sector's
         // bytes to memory in reverse order, corrupting whatever program it loaded.
         "    ldyi 0\n"
         "primLoop:\n"
         "    jsr readByte\n"
         "    jsr decodeByte\n"
         "    txa\n"
         "    eorzp xorAcc\n"
         "    stazp xorAcc\n"
         "    asla\n"
         "    asla\n"
         "    sta outBuf, y\n"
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
         "    ldxi 63\n"
         "decodeLoop:\n"
         "    cmp gcrTable, x\n"
         "    beq decodeFound\n"
         "    dex\n"
         "    bpl decodeLoop\n"
         "    ldxi 0\n"
         "decodeFound:\n"
         "    rts\n"
         "addrProlog:\n"
         "    db 0xD5, 0xAA, 0x96\n"
         "dataProlog:\n"
         "    db 0xD5, 0xAA, 0xAD\n"
      << gcrTableAsm()
      <<
         // Pads out to exactly 255 bytes (not 256 - see this file's own header comment on byte 0)
         // since `org 0x801` ($-$$ is the byte count emitted since the org line, not an absolute
         // address - see M6502Assembler.cpp's own `$`/`$$` resolution). An oversized body here
         // makes this count underflow, which the assembler's own `times` guard turns into a
         // thrown std::runtime_error rather than silently emitting a huge pad or truncating.
         "times (0xFF-($-$$)) db 0\n";

    std::vector<uint8_t> bytes;
    {
        std::string assembled = assembleM6502(a.str());
        // Byte 0 is the real ROM's own sector-count prefix (see this file's own header
        // comment), prepended here rather than assembled: it's consumed by the ROM itself
        // before jumping to $0801, never executed as part of this code.
        bytes.push_back(static_cast<uint8_t>(sectorCount + 1));
        bytes.insert(bytes.end(), assembled.begin(), assembled.end());
    }
    if (bytes.size() != 256) {
        throw std::runtime_error("buildApple2BootSector: generated boot sector is " +
                                  std::to_string(bytes.size()) + " bytes, not the required 256");
    }
    return bytes;
}

}  // namespace rcc
