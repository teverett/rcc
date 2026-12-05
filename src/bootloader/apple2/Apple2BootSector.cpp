#include "Apple2BootSector.h"

#include <sstream>
#include <stdexcept>

#include "codegen/m6502/M6502Assembler.h"

namespace rcc {

namespace {
constexpr uint32_t kMinSectors = 1;
constexpr uint32_t kMaxSectors = 15;  // track 0 physical sectors 1..15 (v1 scope - see header)

// The 64 on-disk GCR byte values the standard DOS 3.3/ProDOS 6-and-2 translate table produces,
// in 6-bit-index order (index 0-63 -> this byte), each with bit 7 already stripped: every real
// GCR byte on disk has bit 7 set (it's how readByte's own "wait for a ready byte" poll works), so
// it carries no information and buildGcrRam below (this file's own header comment has the full
// story) only ever needs each entry's low 7 bits to place it into its 128-entry RAM table -
// stripping it here instead of in that loop costs this table's own 64 bytes nothing and saves a
// real instruction (`and #0x7F`) paid once per table entry rather than once per entry at all.
constexpr uint8_t kGcrValidBytesLow7[64] = {
    0x16, 0x17, 0x1A, 0x1B, 0x1D, 0x1E, 0x1F, 0x26, 0x27, 0x2B, 0x2C, 0x2D, 0x2E, 0x2F, 0x32, 0x33,
    0x34, 0x35, 0x36, 0x37, 0x39, 0x3A, 0x3B, 0x3C, 0x3D, 0x3E, 0x3F, 0x4B, 0x4D, 0x4E, 0x4F, 0x53,
    0x56, 0x57, 0x59, 0x5A, 0x5B, 0x5C, 0x5D, 0x5E, 0x5F, 0x65, 0x66, 0x67, 0x69, 0x6A, 0x6B, 0x6C,
    0x6D, 0x6E, 0x6F, 0x72, 0x73, 0x74, 0x75, 0x76, 0x77, 0x79, 0x7A, 0x7B, 0x7C, 0x7D, 0x7E, 0x7F,
};

std::string gcrTableAsm() {
    std::ostringstream out;
    out << "gcrTable:\n";
    for (int row = 0; row < 8; row++) {
        out << "    db ";
        for (int col = 0; col < 8; col++) {
            if (col) out << ", ";
            out << "0x" << std::hex << std::uppercase << static_cast<int>(kGcrValidBytesLow7[row * 8 + col])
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
// UNVERIFIED AGAINST REAL DISK II TIMING for everything past this point, though the GCR decode's
// own timing (point 1 below) was: the 342-nibble -> 256-byte reconstruction this generates
// (searchDataProlog onward, below) is this project's own best-effort reconstruction of the
// classic Apple 6-and-2 de-interleave/dewhitening chain, from the written description in the
// feature plan, not from running it against real Disk II hardware/timing. One deliberate
// departure from the textbook algorithm remains, forced by this format's byte budget:
//   1. [RESOLVED] GCR decode used to be a 64-byte table + linear search, taking up to ~640
//      cycles for one nibble, confirmed against real Disk II/MAME timing to be the root cause of
//      two symptoms (see docs/known-bugs.md's own `--format=a2boot` entry): several sectors never
//      getting read at all, and a loss of alignment partway through a data field under MAME's
//      real timing model. Fixed by building a dense, directly-indexed 128-entry table in zero-page
//      RAM once at startup (buildGcrRam below) - the same trick the real Disk II boot PROM itself
//      uses (disassembled this session) - turning every nibble decode into a single indexed load.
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
         "gcrRam = 24\n"  // 128 bytes (zp 24..151) - the dense decode table buildGcrRam below fills
         // Same 128 physical bytes as gcrRam above, indexed from the opposite end: gcrRamRead+X
         // for X = a raw GCR byte (always 0x80..0xFF, every real GCR byte's own bit 7) wraps mod
         // 256 straight to 24..151 (152+128=280, mod 256 = 24; 152+255=407, mod 256 = 151) - the
         // same 128 bytes buildGcrRam filled via gcrRam+Y for Y=0..127. This lets secLoop's/
         // primLoop's own inlined decode (see their own comments on why they're inlined at all)
         // index gcrRam directly by the raw byte with no `and #0x7F` stripping it first: that
         // single instruction's 2 cycles, confirmed this session by directly counting py65 CPU
         // cycles against a disk-clock-paced (not CPU-paced) simulated GCR stream, was the exact
         // difference between primLoop's own per-nibble cost (34 cycles, consistent every single
         // iteration, not an occasional spike) and the real Disk II's own ~32-cycle/nibble budget
         // - the last 2 cycles standing between this boot sector and actually keeping up with a
         // real spinning disk, not just looking fast on an idealized/CPU-paced test stream.
         "gcrRamRead = 152\n"
         "_start:\n"
         "    sei\n"
         // Builds a dense, directly-indexed 128-entry decode table in zero-page RAM from
         // gcrTable's own 64 known-valid-byte entries (each already stored with bit 7 stripped -
         // see gcrTableAsm()'s own comment), the same one-time-setup-cost trick the real Disk II
         // boot PROM uses (disassembled this session, src/bootloader/... git history has the raw
         // listing): decodeByte's old 64-entry linear search cost up to ~640 cycles for one
         // nibble, confirmed via directly counting py65 CPU cycles against a realistic GCR stream
         // (~514 cycles/nibble average) - against the real Disk II hardware's own fixed budget of
         // ~32 cycles/nibble (4us/bit * 8 bits at ~1MHz), making this boot sector's own read loop
         // roughly 16x too slow to keep up with a real spinning disk. That explains both this
         // format's own already-fixed "several sectors never get read" symptom (the search
         // restarts land wherever the disk has *actually* rotated to by then, not where this
         // sector's own bookkeeping thinks it is) and the still-open MAME-timing entry in
         // docs/known-bugs.md (stray D5/AA sync bytes appearing mid-"342 nibble" window - the
         // real disk has already rotated into the next field's own prolog before this sector's
         // slow decode loop catches up). Paid once, before any nibble is ever read, so its own
         // O(64) cost here doesn't matter: every nibble read afterward becomes a single indexed
         // load (~6 cycles) instead of a worst-case 64-entry scan.
         "    ldxi 63\n"
         "buildGcrRam:\n"
         "    lda gcrTable, x\n"
         "    tay\n"
         "    stxzp gcrRam, y\n"
         "    dex\n"
         "    bpl buildGcrRam\n"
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
         // Matches the incoming byte stream against addrProlog, 3 bytes at a time via X counting
         // down from 2 (addrProlog is stored reversed - see its own definition below - so X=2
         // checks the prolog's logically-first byte against the chronologically-first byte read,
         // same as X counting up through a forward-stored table would, but one instruction
         // cheaper: dex/bpl needs no separate upper-bound compare the way inx/cpxi 3 did). Any
         // mismatch restarts the whole 3-byte match from X=2 rather than rescanning for an
         // overlapping D5 mid-pattern (see this file's own header comment on simplifications).
         "searchAddrProlog:\n"
         "    ldxi 2\n"
         "saLoop:\n"
         "    jsr readByte\n"
         "    cmp addrProlog, x\n"
         "    bne searchAddrProlog\n"
         "    dex\n"
         "    bpl saLoop\n"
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
         // Marks this sector slot seen by incrementing it directly (0 -> 1) rather than loading
         // and storing a literal 1 - one instruction instead of two, since A doesn't need to hold
         // the new value afterward.
         "    inczp seenTable, x\n"
         // Same table-driven match as searchAddrProlog (including its own reversed-table/
         // counting-down trick), against dataProlog.
         "searchDataProlog:\n"
         "    ldxi 2\n"
         "sdLoop:\n"
         "    jsr readByte\n"
         "    cmp dataProlog, x\n"
         "    bne searchDataProlog\n"
         "    dex\n"
         "    bpl sdLoop\n"
         "    ldai 0\n"
         "    stazp xorAcc\n"
         // Secondary phase: read+dewhiten the first 86 of the 342 nibbles to stay in sync with
         // the stream (see this file's own header comment on why their low-2-bit payload is
         // discarded rather than folded into the final bytes). readByte/decodeByte are inlined
         // here rather than called (see this file's own header comment on why) - "bpl secLoop"
         // re-polling Q6L works out to the same re-poll readByte's own "bpl readByte" would have
         // done, since secLoop's own first instruction, like readByte's, is the Q6L poll itself.
         "    ldyi 86\n"
         "secLoop:\n"
         "    lda Q6L\n"
         "    bpl secLoop\n"
         "    tax\n"
         "    ldazp gcrRamRead, x\n"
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
         // readByte/decodeByte are inlined here too, same reasoning as secLoop above - this is
         // the hot loop (256 of the 342 nibbles/sector) where it matters most: confirmed via
         // directly counting py65 CPU cycles that the old jsr-based readByte+decodeByte pair cost
         // roughly 24 cycles of pure call/return overhead per nibble on top of everything else,
         // real money against the real Disk II's own ~32-cycles/nibble budget.
         "    ldyi 0\n"
         "primLoop:\n"
         "    lda Q6L\n"
         "    bpl primLoop\n"
         "    tax\n"
         "    ldazp gcrRamRead, x\n"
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
         // Still a real shared subroutine for searchAddrProlog/searchDataProlog/skipVolTrack/the
         // sector-number decode above - only secLoop/primLoop (the two hot, high-iteration-count
         // loops, 342 calls/sector between them) inline their own copies of this and of the GCR
         // decode below, trading a few bytes here for removing JSR/RTS's own ~24-cycle/nibble
         // round-trip from the loops where it was costing the most (see secLoop's/primLoop's own
         // comment).
         "readByte:\n"
         "    lda Q6L\n"
         "    bpl readByte\n"
         "    rts\n"
         // gcrRam (see buildGcrRam above) gives O(1) GCR decode wherever it's used, inlined into
         // secLoop/primLoop or not: strip the raw byte's always-set bit 7 (every real GCR byte
         // has it, and it carries no information once stripped - see buildGcrRam's own comment)
         // down to the 7-bit index buildGcrRam filled gcrRam with, then look that index up.
         // Both stored reversed (index 0 = the real prolog's last byte) to match
         // searchAddrProlog's/searchDataProlog's own X-counts-down-from-2 scan.
         "addrProlog:\n"
         "    db 0x96, 0xAA, 0xD5\n"
         "dataProlog:\n"
         "    db 0xAD, 0xAA, 0xD5\n"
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
