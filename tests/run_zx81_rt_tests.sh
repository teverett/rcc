#!/usr/bin/env bash
# Runs --target=z80-zx81 programs against src/rt/zx81/ on tests/zx81_sim.py (z80-python with a
# 16K ZX81 memory map, BASIC's USR entry state, and stand-ins for the ROM's FAST/SLOW/COPY entry
# points). Covers the linker's entry object (FAST/SLOW switching, USR return value, load address)
# and every runtime function. The ROM itself is not run: see zx81_sim.py's header comment for
# what the stand-ins check.
#
# Usage: tests/run_zx81_rt_tests.sh [path/to/rcc]

set -eu

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT_DIR="$(cd "$SCRIPT_DIR/.." && pwd)"
RCC="$ROOT_DIR/build/bin/rcc"
for arg in "$@"; do
    case "$arg" in
        *) RCC="$arg" ;;
    esac
done
RCC="$(cd "$(dirname "$RCC")" && pwd)/$(basename "$RCC")"

if [ ! -x "$RCC" ]; then
    echo "rcc binary not found at $RCC - build it first ('make')" >&2
    exit 1
fi
if ! python3 -c "import z80_python" >/dev/null 2>&1; then
    echo "z80-python not found - install it (e.g. 'pip install z80-python')" >&2
    exit 1
fi

tmpdir="$(mktemp -d)"
trap 'rm -rf "$tmpdir"' EXIT
cd "$tmpdir"

fail=0

cp "$ROOT_DIR/src/rt/zx81/zx81.h" "$ROOT_DIR/src/rt/zx81/zx81.c" .
"$RCC" --target=z80-zx81 --format=coff zx81.c >/dev/null

# build NAME [link flags...]: compiles NAME.c and links NAME.raw against zx81.o.
build() {
    local name="$1"
    shift
    "$RCC" --target=z80-zx81 --format=coff "$name.c" >/dev/null
    "$RCC" --link --target=z80-zx81 --format=raw "$@" --out="$name.raw" "build/$name.o" build/zx81.o
}

# check IMAGE NAME: runs the Python assertions on stdin with `sim_for(**kw)` building a Zx81Sim
# on IMAGE.raw; prints PASS/FAIL NAME.
check() {
    local image="$1"
    local name="$2"
    if python3 - "$ROOT_DIR/tests" "$PWD/$image.raw" <<PY; then
import sys
sys.path.insert(0, sys.argv[1])
from zx81_sim import Zx81Sim, SimError, DFILE, NEWLINE, SV_CDFLAG
path = sys.argv[2]
def sim_for(**kw):
    return Zx81Sim(path, **kw)
$(cat)
PY
        echo "PASS $name"
    else
        echo "FAIL $name" >&2
        fail=1
    fi
}

cat >entry.c <<'EOF'
int main() {
    return 1234;
}
EOF
build entry
check entry entry_slow_returns_bc_and_restores_slow <<'EOF'
sim = sim_for(slow=True)
assert sim.run() == 1234
assert sim.ram[SV_CDFLAG] & 0xC0 == 0xC0, hex(sim.ram[SV_CDFLAG])
assert sim.display_on
EOF
check entry entry_fast_returns_bc_and_stays_fast <<'EOF'
sim = sim_for(slow=False)
assert sim.run() == 1234
assert sim.ram[SV_CDFLAG] & 0xC0 == 0
assert not sim.display_on
assert sim.frames == []
EOF

cp entry.c entry_base.c
build entry_base --base='$5000'
check entry_base entry_links_at_base_option <<'EOF'
sim = sim_for(base=0x5000, ramtop=0x5000)
assert sim.run() == 1234
EOF

# The plain `z80` entry object sets SP to $FF00, outside a 16K ZX81's RAM.
"$RCC" --target=z80 --format=coff entry.c >/dev/null
"$RCC" --link --target=z80 --format=raw --base='$6000' --out=plain.raw build/entry.o
check plain plain_z80_entry_is_rejected_by_the_model <<'EOF'
try:
    sim_for(slow=False).run()
except SimError as e:
    assert "outside RAM" in str(e), e
else:
    raise AssertionError("plain z80 entry ran")
EOF

if "$RCC" --link --target=z80-zx81 --format=raw --base='$7C00' --out=high.raw build/entry.o build/zx81.o 2>high.err; then
    echo "FAIL link_rejects_image_past_8000 (linked)" >&2
    fail=1
elif grep -q 'below \$8000' high.err; then
    echo "PASS link_rejects_image_past_8000"
else
    echo "FAIL link_rejects_image_past_8000: $(cat high.err)" >&2
    fail=1
fi
if "$RCC" --link --target=z80-zx81 --format=raw --base='$7000' --out=fits.raw build/entry.o 2>fits.err; then
    echo "PASS link_accepts_image_below_8000"
else
    echo "FAIL link_accepts_image_below_8000: $(cat fits.err)" >&2
    fail=1
fi

if "$RCC" --target=z80-zx81 --format=raw --out=single.raw entry.c 2>single.err; then
    echo "FAIL single_file_raw_is_rejected (built)" >&2
    fail=1
elif grep -q 'needs --link' single.err; then
    echo "PASS single_file_raw_is_rejected"
else
    echo "FAIL single_file_raw_is_rejected: $(cat single.err)" >&2
    fail=1
fi
if "$RCC" --target=z80-zx81 --format=coff --out=single.o entry.c 2>single.err; then
    echo "PASS single_file_coff_still_compiles"
else
    echo "FAIL single_file_coff_still_compiles: $(cat single.err)" >&2
    fail=1
fi

# Turning SLOW mode on with the ROM and then running C code (which moves IX) is what
# zx81_show() avoids; the model must catch it.
cat >ix_clobber.c <<'EOF'
int helper(int x) {
    int y;
    y = x + 1;
    while (y < 30000) y = y + 1;
    return y;
}
int main() {
    asm {
        call 3883
    }
    return helper(1);
}
EOF
build ix_clobber
check ix_clobber slow_mode_c_code_is_rejected_by_the_model <<'EOF'
try:
    sim_for(slow=False, frame_steps=200).run()
except SimError as e:
    assert "JP (IX)" in str(e), e
else:
    raise AssertionError("C code ran under SLOW mode")
EOF

cat >charcode.c <<'EOF'
#include "zx81.h"
int main() {
    if (zx81_char_code('A') != 38) return 1;
    if (zx81_char_code('z') != 63) return 2;
    if (zx81_char_code('0') != 28) return 3;
    if (zx81_char_code('9') != 37) return 4;
    if (zx81_char_code(' ') != 0) return 5;
    if (zx81_char_code('"') != 11) return 6;
    if (zx81_char_code('.') != 27) return 7;
    if (zx81_char_code('!') != 15) return 8;
    if (zx81_char_code('/') != 24) return 9;
    return 0;
}
EOF
build charcode
check charcode zx81_char_code_maps_letters_digits_and_punctuation <<'EOF'
assert sim_for(slow=False).run() == 0
EOF

cat >printall.c <<'EOF'
#include "zx81.h"
int main() {
    return zx81_print_at(0, 0, "\"$:?()><=+-*/;,.0123456789abcxyz");
}
EOF
build printall
check printall zx81_print_at_converts_every_mapped_character <<'EOF'
sim = sim_for(slow=False)
assert sim.run() == 32
assert sim.screen()[0] == "\"$:?()><=+-*/;,.0123456789ABCXYZ", sim.screen()[0]
EOF

cat >print.c <<'EOF'
#include "zx81.h"
int main() {
    unsigned char a;
    unsigned char b;
    a = zx81_print_at(3, 5, "HELLO");
    b = zx81_print_at(23, 30, "WORLD");
    return a * 10 + b;
}
EOF
build print
check print zx81_print_at_writes_and_clips_at_line_end <<'EOF'
sim = sim_for(slow=False)
assert sim.run() == 52
s = sim.screen()
assert s[3] == " " * 5 + "HELLO" + " " * 22, repr(s[3])
assert s[23] == " " * 30 + "WO", repr(s[23])
assert all(len(line) == 32 for line in s)
EOF
check print zx81_print_at_writes_nothing_into_a_collapsed_file <<'EOF'
sim = sim_for(slow=False, collapsed=True)
before = bytes(sim.ram[DFILE:sim.dfile_end + 1])
assert sim.run() == 0
assert bytes(sim.ram[DFILE:sim.dfile_end + 1]) == before
EOF

cat >cell.c <<'EOF'
#include "zx81.h"
int main() {
    if (zx81_cell(0, 0) != 16510) return 1;
    if (zx81_cell(1, 0) != 16543) return 2;
    if (zx81_cell(23, 31) != 16510 + 23 * 33 + 31) return 3;
    if (zx81_cell(0, 32) != 0) return 4;
    if (zx81_cell(24, 0) != 0) return 5;
    if (zx81_put_code(2, 1, 38 + ZX81_INVERSE) != 1) return 6;
    if (zx81_put_code(2, 40, 38) != 0) return 7;
    return 0;
}
EOF
build cell
check cell zx81_cell_and_put_code_address_expanded_file <<'EOF'
sim = sim_for(slow=False)
assert sim.run() == 0, "returned nonzero"
assert sim.ram[DFILE + 1 + 2 * 33 + 1] == 38 + 128
EOF

cat >cellc.c <<'EOF'
#include "zx81.h"
int main() {
    if (zx81_cell(0, 0) != 0) return 1;
    if (zx81_put_code(5, 0, 38) != 0) return 2;
    return 0;
}
EOF
build cellc
check cellc zx81_cell_and_put_code_refuse_missing_cells <<'EOF'
sim = sim_for(slow=False, collapsed=True)
assert sim.run() == 0
assert all(b == NEWLINE for b in sim.ram[DFILE:sim.dfile_end])
EOF

cat >cls.c <<'EOF'
#include "zx81.h"
int main() {
    zx81_cls();
    return 0;
}
EOF
build cls
check cls zx81_cls_blanks_expanded_file <<'EOF'
sim = sim_for(slow=False)
for row in range(24):
    for col in range(32):
        sim.ram[DFILE + 1 + row * 33 + col] = 38 + (row + col) % 26
assert sim.run() == 0
assert sim.screen() == [" " * 32] * 24
assert sim.ram[DFILE] == NEWLINE and sim.ram[sim.dfile_end - 1] == NEWLINE
EOF
check cls zx81_cls_leaves_collapsed_file_alone <<'EOF'
sim = sim_for(slow=False, collapsed=True)
assert sim.run() == 0
assert all(b == NEWLINE for b in sim.ram[DFILE:sim.dfile_end])
assert sim.ram[sim.dfile_end] == 0x80
EOF

cat >show.c <<'EOF'
#include "zx81.h"
int main() {
    unsigned char n;
    n = zx81_print_at(0, 0, "SHOWN");
    zx81_show(3);
    return n + 100;
}
EOF
build show
check show zx81_show_runs_frames_then_returns_to_fast <<'EOF'
sim = sim_for(slow=False, frame_steps=50)
assert sim.run() == 105
assert len(sim.frames) >= 3, len(sim.frames)
assert sim.frames[0][0].startswith("SHOWN")
assert not sim.display_on
EOF
check show zx81_show_counts_frames_from_frames_sysvar <<'EOF'
sim = sim_for(slow=False, frame_steps=50)
sim.run()
assert len(sim.frames) in (3, 4), len(sim.frames)
assert sim.word(0x4034) & 0x8000
EOF

cat >show_slow.c <<'EOF'
#include "zx81.h"
int main() {
    zx81_show(2);
    return 7;
}
EOF
build show_slow
check show_slow zx81_show_inside_a_slow_entry <<'EOF'
sim = sim_for(slow=True, frame_steps=50)
assert sim.run() == 7
assert sim.display_on
EOF

cat >key.c <<'EOF'
#include "zx81.h"
int main() {
    return zx81_key_row(5) * 256 + zx81_key_row(4);
}
EOF
build key
check key zx81_key_row_selects_half_row <<'EOF'
sim = sim_for(slow=False, keys={(5, 0)})
r = sim.run()
assert r >> 8 == 0xFE, hex(r)
assert r & 0xFF == 0xFF, hex(r)
EOF
check key zx81_key_row_reports_no_key <<'EOF'
sim = sim_for(slow=False, keys={(0, 3)})
assert sim.run() == 0xFFFF
EOF

cat >copy.c <<'EOF'
#include "zx81.h"
int main() {
    zx81_print_at(21, 0, "LAST");
    zx81_print_at(22, 0, "HIDDEN");
    zx81_copy();
    return 3;
}
EOF
build copy
check copy zx81_copy_prints_top_22_rows <<'EOF'
sim = sim_for(slow=False)
assert sim.run() == 3
assert len(sim.copies) == 1
assert len(sim.copies[0]) == 22
assert sim.copies[0][21].startswith("LAST")
EOF
check copy zx81_copy_from_slow_entry <<'EOF'
sim = sim_for(slow=True)
assert sim.run() == 3
assert len(sim.copies) == 1
EOF

cat >ramtop.c <<'EOF'
#include "zx81.h"
int main() {
    return zx81_ramtop();
}
EOF
build ramtop
check ramtop zx81_ramtop_reads_sysvar <<'EOF'
assert sim_for(slow=False).run() == 0x6000
EOF
check ramtop zx81_ramtop_reads_other_value <<'EOF'
assert sim_for(slow=False, ramtop=0x7800).run() == 0x7800
EOF

exit $fail
