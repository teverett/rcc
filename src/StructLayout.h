#pragma once

#include <string>
#include <vector>

#include "Type.h"

namespace rcc {

// One resolved field of a struct, in declaration order. `type` is already
// fully resolved (nested struct members have their own structSize/
// structAlign filled in too). `arraySize` is 0 for a scalar member, the
// element count for an array member (same "0 = scalar" convention as
// ir::Slot::arraySize).
struct StructMember {
    std::string name;
    Type type;
    int arraySize = 0;
    int byteOffset = 0;
};

struct StructLayout {
    std::string tag;
    std::vector<StructMember> members;
    int size = 0;
    int align = 0;
    // True when this layout came from computeUnionLayout() rather than
    // computeStructLayout() - kept here (rather than left for the caller to
    // track separately) so error messages naming this layout's own tag can
    // say "union"/"struct" correctly without threading a second flag
    // alongside it everywhere a StructLayout is already passed around.
    bool isUnion = false;
};

// Computes byte offsets, overall size, and overall alignment for a
// struct's members, given their already-resolved types. `members` must
// be supplied in declaration order; this function does not look
// anything up by name/tag.
//
// When `packed` is false: each member is aligned to its own width (an
// array member to its element width, a nested struct/union member to its
// own structAlign), overall alignment is the widest member's alignment,
// and overall size is padded up to that alignment (so an array of this
// struct stays aligned).
//
// When `packed` is true ('@packed' on the struct's own definition):
// members are laid out back-to-back with no inter-member padding,
// overall alignment is 1, and overall size is the exact byte sum - no
// trailing padding either.
StructLayout computeStructLayout(const std::string &tag, const std::vector<StructMember> &members,
                                  const TypeWidths &widths, bool packed = false);

// Same inputs/shape of result as computeStructLayout(), but every member
// starts at byte offset 0 (a union's members all overlap the same
// storage) and the overall size is the single widest member's own size,
// not their sum. Overall alignment is still the widest member's
// alignment; `packed` still forces alignment 1, which can only ever
// shrink the result (a union's own size, being just the widest member's,
// is already its own alignment's multiple whenever every member's own
// size is itself a multiple of its own alignment - true for every type
// this subset has - so `packed` has no effect on `size` here the way it
// does for computeStructLayout()'s own trailing padding).
StructLayout computeUnionLayout(const std::string &tag, const std::vector<StructMember> &members,
                                 const TypeWidths &widths, bool packed = false);

}  // namespace rcc
