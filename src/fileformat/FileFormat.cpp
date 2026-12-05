#include "FileFormat.h"

#include <cstdint>
#include <unordered_set>

#include "fileformat/aout/AoutFormat.h"
#include "fileformat/coff/CoffFormat.h"
#include "fileformat/elf/ElfFormat.h"
#include "fileformat/macho/MachOFormat.h"
#include "fileformat/raw/RawFormat.h"
#include "fileformat/rim/RimFormat.h"
#include "fileformat/ptr/PtrFormat.h"
#include "fileformat/a7out/A7outFormat.h"
#include "fileformat/list/ListFormat.h"
#include "fileformat/dos33/Dos33Format.h"
#include "fileformat/prodos/ProDosFormat.h"
#include "fileformat/cmd/CmdFormat.h"
#include "fileformat/colecorom/ColecoRomFormat.h"
#include "fileformat/decb/DecbFormat.h"
#include "fileformat/uf2/Uf2Format.h"
#include "fileformat/prg/PrgFormat.h"
#include "fileformat/atari/AtariExeFormat.h"
#include "fileformat/atari2600/Atari2600RomFormat.h"
#include "fileformat/nes/NesRomFormat.h"
#include "fileformat/a5200/Atari5200RomFormat.h"
#include "fileformat/intvbin/IntvBinFormat.h"
#include "fileformat/sna/SnaFormat.h"
#include "fileformat/amsdos/AmsdosFormat.h"
#include "fileformat/vectrex/VectrexFormat.h"
#include "fileformat/dfs/DfsFormat.h"
#include "fileformat/msxrom/MsxRomFormat.h"
#include "fileformat/smsrom/SmsRomFormat.h"
#include "fileformat/hex/IntelHexFormat.h"
#include "fileformat/ace/AceFormat.h"
#include "fileformat/gameboyrom/GameboyRomFormat.h"
#include "fileformat/snesrom/SnesRomFormat.h"
#include "fileformat/apple2boot/Apple2BootDisk.h"
#include "fileformat/pcbiosboot/PcBiosBootDisk.h"
#include "fileformat/trs80boot/Trs80BootDisk.h"
#include "fileformat/esp8266image/Esp8266ImageFormat.h"
#include "fileformat/amigahunk/AmigaHunkFormat.h"

namespace rcc {

std::unique_ptr<FileFormatWriter> makeFileFormatWriter(FileFormatKind kind) {
    switch (kind) {
        case FileFormatKind::Coff:
            return std::make_unique<CoffFormatWriter>();
        case FileFormatKind::Elf:
            return std::make_unique<ElfFormatWriter>();
        case FileFormatKind::MachO:
            return std::make_unique<MachOFormatWriter>();
        case FileFormatKind::Aout:
            return std::make_unique<AoutFormatWriter>();
        case FileFormatKind::Raw:
            return std::make_unique<RawFormatWriter>();
        case FileFormatKind::Rim:
            return std::make_unique<RimFormatWriter>();
        case FileFormatKind::Ptr:
            return std::make_unique<PtrFormatWriter>();
        case FileFormatKind::A7out:
            return std::make_unique<A7outFormatWriter>();
        case FileFormatKind::List:
            return std::make_unique<ListFormatWriter>();
        case FileFormatKind::Dos33:
            return std::make_unique<Dos33FormatWriter>();
        case FileFormatKind::ProDos:
            return std::make_unique<ProDosFormatWriter>();
        case FileFormatKind::Cmd:
            return std::make_unique<CmdFormatWriter>();
        case FileFormatKind::ColecoRom:
            return std::make_unique<ColecoRomFormatWriter>();
        case FileFormatKind::Decb:
            return std::make_unique<DecbFormatWriter>();
        case FileFormatKind::Prg:
            return std::make_unique<PrgFormatWriter>();
        case FileFormatKind::AtariExe:
            return std::make_unique<AtariExeFormatWriter>();
        case FileFormatKind::Atari2600Rom:
            return std::make_unique<Atari2600RomFormatWriter>();
        case FileFormatKind::NesRom:
            return std::make_unique<NesRomFormatWriter>();
        case FileFormatKind::Atari5200Rom:
            return std::make_unique<Atari5200RomFormatWriter>();
        case FileFormatKind::IntvBin:
            return std::make_unique<IntvBinFormatWriter>();
        case FileFormatKind::Sna:
            return std::make_unique<SnaFormatWriter>();
        case FileFormatKind::Amsdos:
            return std::make_unique<AmsdosFormatWriter>();
        case FileFormatKind::VectrexRom:
            return std::make_unique<VectrexRomFormatWriter>();
        case FileFormatKind::Dfs:
            return std::make_unique<DfsFormatWriter>();
        case FileFormatKind::MsxRom:
            return std::make_unique<MsxRomFormatWriter>();
        case FileFormatKind::Sms:
            return std::make_unique<SmsRomFormatWriter>(/*isGameGear=*/false);
        case FileFormatKind::GameGear:
            return std::make_unique<SmsRomFormatWriter>(/*isGameGear=*/true);
        case FileFormatKind::IntelHex:
            return std::make_unique<IntelHexFormatWriter>();
        case FileFormatKind::Ace:
            return std::make_unique<AceFormatWriter>();
        case FileFormatKind::Uf2:
            return std::make_unique<Uf2FormatWriter>();
        case FileFormatKind::GameboyRom:
            return std::make_unique<GameboyRomFormatWriter>();
        case FileFormatKind::SnesRom:
            return std::make_unique<SnesRomFormatWriter>();
        case FileFormatKind::Apple2Boot:
            return std::make_unique<Apple2BootDiskWriter>();
        case FileFormatKind::PcBiosImg:
            return std::make_unique<PcBiosBootDiskWriter>();
        case FileFormatKind::Trs80M1Boot:
            return std::make_unique<Trs80BootDiskWriter>(/*isModel3=*/false);
        case FileFormatKind::Trs80M3Boot:
            return std::make_unique<Trs80BootDiskWriter>(/*isModel3=*/true);
        case FileFormatKind::Esp8266Img:
            return std::make_unique<Esp8266ImageFormatWriter>();
        case FileFormatKind::AmigaHunk:
            return std::make_unique<AmigaHunkFormatWriter>();
    }
    return nullptr;
}

std::unique_ptr<FileFormatReader> makeFileFormatReader(FileFormatKind kind) {
    switch (kind) {
        case FileFormatKind::Coff:
            return std::make_unique<CoffFormatReader>();
        case FileFormatKind::Elf:
            return std::make_unique<ElfFormatReader>();
        case FileFormatKind::MachO:
            return std::make_unique<MachOFormatReader>();
        case FileFormatKind::Aout:
            return std::make_unique<AoutFormatReader>();
        case FileFormatKind::Raw:
            return std::make_unique<RawFormatReader>();
        case FileFormatKind::Rim:
            return std::make_unique<RimFormatReader>();
        case FileFormatKind::Ptr:
            return std::make_unique<PtrFormatReader>();
        case FileFormatKind::A7out:
            return std::make_unique<A7outFormatReader>();
        case FileFormatKind::List:
            return std::make_unique<ListFormatReader>();
        case FileFormatKind::Dos33:
            return std::make_unique<Dos33FormatReader>();
        case FileFormatKind::ProDos:
            return std::make_unique<ProDosFormatReader>();
        case FileFormatKind::Cmd:
            return std::make_unique<CmdFormatReader>();
        case FileFormatKind::ColecoRom:
            return std::make_unique<ColecoRomFormatReader>();
        case FileFormatKind::Decb:
            return std::make_unique<DecbFormatReader>();
        case FileFormatKind::Prg:
            return std::make_unique<PrgFormatReader>();
        case FileFormatKind::AtariExe:
            return std::make_unique<AtariExeFormatReader>();
        case FileFormatKind::Atari2600Rom:
            return std::make_unique<Atari2600RomFormatReader>();
        case FileFormatKind::NesRom:
            return std::make_unique<NesRomFormatReader>();
        case FileFormatKind::Atari5200Rom:
            return std::make_unique<Atari5200RomFormatReader>();
        case FileFormatKind::IntvBin:
            return std::make_unique<IntvBinFormatReader>();
        case FileFormatKind::Sna:
            return std::make_unique<SnaFormatReader>();
        case FileFormatKind::Amsdos:
            return std::make_unique<AmsdosFormatReader>();
        case FileFormatKind::VectrexRom:
            return std::make_unique<VectrexRomFormatReader>();
        case FileFormatKind::Dfs:
            return std::make_unique<DfsFormatReader>();
        case FileFormatKind::MsxRom:
            return std::make_unique<MsxRomFormatReader>();
        case FileFormatKind::Sms:
        case FileFormatKind::GameGear:
            return std::make_unique<SmsRomFormatReader>();
        case FileFormatKind::IntelHex:
            return std::make_unique<IntelHexFormatReader>();
        case FileFormatKind::Ace:
            return std::make_unique<AceFormatReader>();
        case FileFormatKind::Uf2:
            return std::make_unique<Uf2FormatReader>();
        case FileFormatKind::GameboyRom:
            return std::make_unique<GameboyRomFormatReader>();
        case FileFormatKind::SnesRom:
            return std::make_unique<SnesRomFormatReader>();
        case FileFormatKind::Apple2Boot:
            return std::make_unique<Apple2BootDiskReader>();
        case FileFormatKind::PcBiosImg:
            return std::make_unique<PcBiosBootDiskReader>();
        case FileFormatKind::Trs80M1Boot:
            return std::make_unique<Trs80BootDiskReader>(/*isModel3=*/false);
        case FileFormatKind::Trs80M3Boot:
            return std::make_unique<Trs80BootDiskReader>(/*isModel3=*/true);
        case FileFormatKind::Esp8266Img:
            return std::make_unique<Esp8266ImageFormatReader>();
        case FileFormatKind::AmigaHunk:
            return std::make_unique<AmigaHunkFormatReader>();
    }
    return nullptr;
}

std::optional<FileFormatKind> fileFormatKindFromName(const std::string &name) {
    if (name == "coff") return FileFormatKind::Coff;
    if (name == "elf") return FileFormatKind::Elf;
    if (name == "macho") return FileFormatKind::MachO;
    if (name == "aout") return FileFormatKind::Aout;
    if (name == "objraw") return FileFormatKind::Raw;
    if (name == "raw") return FileFormatKind::Raw;
    if (name == "rim") return FileFormatKind::Rim;
    if (name == "ptr") return FileFormatKind::Ptr;
    if (name == "a7out") return FileFormatKind::A7out;
    if (name == "list") return FileFormatKind::List;
    if (name == "dos33") return FileFormatKind::Dos33;
    if (name == "prodos") return FileFormatKind::ProDos;
    if (name == "cmd") return FileFormatKind::Cmd;
    if (name == "colecorom") return FileFormatKind::ColecoRom;
    if (name == "decb") return FileFormatKind::Decb;
    if (name == "prg") return FileFormatKind::Prg;
    if (name == "atari") return FileFormatKind::AtariExe;
    if (name == "a26") return FileFormatKind::Atari2600Rom;
    if (name == "nes") return FileFormatKind::NesRom;
    if (name == "a5200") return FileFormatKind::Atari5200Rom;
    if (name == "intvbin") return FileFormatKind::IntvBin;
    if (name == "sna") return FileFormatKind::Sna;
    if (name == "amsdos") return FileFormatKind::Amsdos;
    if (name == "vectrex") return FileFormatKind::VectrexRom;
    if (name == "ssd") return FileFormatKind::Dfs;
    if (name == "msxrom") return FileFormatKind::MsxRom;
    if (name == "sms") return FileFormatKind::Sms;
    if (name == "gg") return FileFormatKind::GameGear;
    if (name == "hex") return FileFormatKind::IntelHex;
    if (name == "ace") return FileFormatKind::Ace;
    if (name == "uf2") return FileFormatKind::Uf2;
    if (name == "gbrom") return FileFormatKind::GameboyRom;
    if (name == "snesrom") return FileFormatKind::SnesRom;
    if (name == "a2boot") return FileFormatKind::Apple2Boot;
    if (name == "img") return FileFormatKind::PcBiosImg;
    if (name == "trs80m1boot") return FileFormatKind::Trs80M1Boot;
    if (name == "trs80m3boot") return FileFormatKind::Trs80M3Boot;
    if (name == "esp8266img") return FileFormatKind::Esp8266Img;
    if (name == "hunk") return FileFormatKind::AmigaHunk;
    return std::nullopt;
}

std::string fileFormatName(FileFormatKind kind) {
    switch (kind) {
        case FileFormatKind::Coff:
            return "coff";
        case FileFormatKind::Elf:
            return "elf";
        case FileFormatKind::MachO:
            return "macho";
        case FileFormatKind::Aout:
            return "aout";
        case FileFormatKind::Raw:
            return "raw";
        case FileFormatKind::Rim:
            return "rim";
        case FileFormatKind::Ptr:
            return "ptr";
        case FileFormatKind::A7out:
            return "a7out";
        case FileFormatKind::List:
            return "list";
        case FileFormatKind::Dos33:
            return "dos33";
        case FileFormatKind::ProDos:
            return "prodos";
        case FileFormatKind::Cmd:
            return "cmd";
        case FileFormatKind::ColecoRom:
            return "colecorom";
        case FileFormatKind::Decb:
            return "decb";
        case FileFormatKind::Prg:
            return "prg";
        case FileFormatKind::AtariExe:
            return "atari";
        case FileFormatKind::Atari2600Rom:
            return "a26";
        case FileFormatKind::NesRom:
            return "nes";
        case FileFormatKind::Atari5200Rom:
            return "a5200";
        case FileFormatKind::IntvBin:
            return "intvbin";
        case FileFormatKind::Sna:
            return "sna";
        case FileFormatKind::Amsdos:
            return "amsdos";
        case FileFormatKind::VectrexRom:
            return "vectrex";
        case FileFormatKind::Dfs:
            return "ssd";
        case FileFormatKind::MsxRom:
            return "msxrom";
        case FileFormatKind::Sms:
            return "sms";
        case FileFormatKind::GameGear:
            return "gg";
        case FileFormatKind::IntelHex:
            return "hex";
        case FileFormatKind::Ace:
            return "ace";
        case FileFormatKind::Uf2:
            return "uf2";
        case FileFormatKind::GameboyRom:
            return "gbrom";
        case FileFormatKind::SnesRom:
            return "snesrom";
        case FileFormatKind::Apple2Boot:
            return "a2boot";
        case FileFormatKind::PcBiosImg:
            return "img";
        case FileFormatKind::Trs80M1Boot:
            return "trs80m1boot";
        case FileFormatKind::Trs80M3Boot:
            return "trs80m3boot";
        case FileFormatKind::Esp8266Img:
            return "esp8266img";
        case FileFormatKind::AmigaHunk:
            return "hunk";
    }
    return "";
}

// Checked in this order so COFF's Machine-field-as-magic (weakest signal) never shadows the
// other three formats' real magic numbers.
FileFormatKind detectFileFormat(const std::string &bytes) {
    if (bytes.size() >= 4 && static_cast<uint8_t>(bytes[0]) == 0x7F && bytes[1] == 'E' && bytes[2] == 'L' &&
        bytes[3] == 'F') {
        return FileFormatKind::Elf;
    }
    if (bytes.size() >= 4) {
        uint32_t magic = static_cast<uint8_t>(bytes[0]) | (static_cast<uint8_t>(bytes[1]) << 8) |
                          (static_cast<uint8_t>(bytes[2]) << 16) |
                          (static_cast<uint32_t>(static_cast<uint8_t>(bytes[3])) << 24);
        if (magic == 0xFEEDFACE || magic == 0xFEEDFACF) return FileFormatKind::MachO;
    }
    if (bytes.size() >= 4) {
        uint32_t magic = static_cast<uint8_t>(bytes[0]) | (static_cast<uint8_t>(bytes[1]) << 8) |
                          (static_cast<uint8_t>(bytes[2]) << 16) |
                          (static_cast<uint32_t>(static_cast<uint8_t>(bytes[3])) << 24);
        if (magic == 0407) return FileFormatKind::Aout;
    }
    // COFF has no magic number, only a Machine ID; every target's k<Target>CoffMachine must be
    // listed here or its --format=coff objects fall through to the Raw fallback below.
    static const std::unordered_set<uint16_t> kKnownCoffMachines = {
        0x014C,  // standard Windows i386 COFF
        0x1987,  // pdp7
        0x0086,  // 8086/8088
        0x0D86,  // 8086-dos
        0x5A38,  // z80
        0x5A31,  // z180
        0x6809,  // 6809
        0x6502,  // 6502
        0x2600,  // atari2600
        0x2A03,  // 2a03
        0x5200,  // 5200
        0x9900,  // tms9900
        0xC502,  // 65c02
        0xD816,  // w65816
        0x8080,  // 8080
        0x5708,  // stm8
        0x8008,  // 8008
        0x6328,  // mc68328
        0x6800,  // m68k
        0x16C3,  // m16c
        0x32C3,  // m32c
        0x32C4,  // r32c
        0x1121,  // pdp11
        0x1430,  // msp430x
        0x1010,  // pdp10
        0x3386,  // i386
        0xAA64,  // armv8a (AArch64)
        0xA032,  // armv7a (A32)
        0xA007,  // cortex-m3/m4/m7/cortex-m33 (ArmM, Thumb/Thumb-2)
        0x3332,  // stm32
        0x4000,  // r10000/r4000 (MIPS)
        0x5043,  // powerpc
        0x5350,  // sparc
        0x5641,  // vax
        0x3200,  // ns32k
        0x0184,  // alpha
        0x4156,  // avr
        0x5A74,  // saturn
        0x6713,  // tms320c6713 (currently unused - this target has no coff/object support yet,
                 // see Tms320C6713Codegen.h's own header comment; listed here only to satisfy
                 // every target's own reserved-machine-ID convention)
        0x8051,  // 8051/8052/8031/8032 (mcs51)
        0xFC18,  // pic18
        0x16F8,  // pic16
        0x5658,  // vex
        0x1610,  // cp1610/cp1610-intv
        0x6762,  // sm83/sm83-gameboy
        0x4538,  // esp8266
    };
    if (bytes.size() >= 2) {
        uint16_t machine = static_cast<uint8_t>(bytes[0]) | (static_cast<uint8_t>(bytes[1]) << 8);
        if (kKnownCoffMachines.count(machine)) return FileFormatKind::Coff;
    }
    return FileFormatKind::Raw;
}

}  // namespace rcc
