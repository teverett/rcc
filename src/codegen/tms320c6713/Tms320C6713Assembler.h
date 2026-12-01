#pragma once

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace rcc {

// In-process two-pass assembler for the TMS320C6713 (TI C67x), parsing TI's own syntax through
// the shared grammar/rccasm/RccAsm.g4. It encodes every C62x/C67x instruction SPRU733A (the
// TMS320C67x/C67x+ DSP CPU and Instruction Set Reference Guide) defines, on all eight functional
// units (.L1/.S1/.M1/.D1 on the A side, .L2/.S2/.M2/.D2 on the B side), with A0-A15 and B0-B15,
// odd:even register pairs for 40-bit longs and doubles, cross-path (X) operands, every load/
// store address mode including the 15-bit B14/B15 offsets, MVC control registers and [creg]/
// [!creg] predication on B0, B1, B2, A1 and A2. tests/isa/tms320c6713.txt lists every form.
//
//   `ADD (.unit) src1, src2, dst`   destination last; the destination picks the side, an X unit
//                                   lets one source come from the other side. The unit may be
//                                   written as its own word (`ADD .L2X A4,B5,B3`), glued to the
//                                   mnemonic (`ADD.L2`) or left out, in which case the first unit
//                                   and form in SPRU733A's order that takes the operands is used.
//   `LDW (.unit) *mem, dst`, `STW (.unit) src, *mem` with `*R`, `*+R[n]`, `*-R[n]`, `*++R[n]`,
//                                   `*--R[n]`, `*R++[n]`, `*R--[n]` (n a constant or register,
//                                   scaled by the access size) or `(n)` for a byte offset.
//   `B label`                       cst21 = (label - PCE1) >> 2, PCE1 being the address of the
//                                   32-byte fetch packet holding the branch.
//   `MVK`/`MVKL`/`MVKH`/`MVKLH`     MVK takes a signed 16-bit value; MVKL and MVKH take the low
//                                   and high halves of any 32-bit value or label; MVKLH puts a
//                                   16-bit value in the high half.
//
// Every instruction is its own execute packet: the p bit is always 0 and a `||` parallel bar is
// rejected. The assembler inserts no NOPs - delay slots are the caller's job. C64x and C67x+
// instructions, registers and unit spellings are rejected with a message naming the family.
// `db`/`dh`/`dw` emit 1/2/4-byte little-endian data, `org` sets the address, `name = value`
// defines an equate. `__asmline N` maps the following lines to C source line N for error
// messages; `__line N` records a debug-map line. Throws std::runtime_error on any error.
std::string assembleTms320C6713(const std::string &asmText);

std::string assembleTms320C6713DebugMap(const std::string &asmText, const std::string &sourcePath,
                                         const std::vector<std::pair<std::string, bool>> &symbols);

}  // namespace rcc
