#!/usr/bin/env bash
# tms320c6713 instruction coverage through C `asm { }` blocks.
#
# tests/tms320c6713/asm/*.c: each file compiles to a --format=raw image, which runs on
# tests/tms320c6713_sim.py; main's result (B0 at the halt loop) must equal "// EXPECT:". Any
# "// EXPECT_BYTES:" line's little-endian bytes must also appear in the image.
#
# tests/tms320c6713/asm_errors/*.c: each file must fail to compile with a non-zero exit status,
# an error naming "line <EXPECT_ERROR_LINE>:", containing the "// EXPECT_ERROR:" text and the
# offending source text ("// EXPECT_ERROR_TEXT:"), and no output file.
#
# tests/isa/tms320c6713.txt: every encoding entry whose example has no label, org, equate or
# data directive is compiled from inside a C asm { } block, and its expected words must appear
# in the linked image; every REJECT entry must fail the same way from C.
#
# Usage: tests/run_tms320c6713_asm_tests.sh [path/to/rcc]

set -u

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
RCC="${1:-$SCRIPT_DIR/../build/bin/rcc}"

if [ ! -x "$RCC" ]; then
    echo "rcc binary not found at $RCC - build it first ('make')" >&2
    exit 1
fi

tmpdir="$(mktemp -d)"
trap 'rm -rf "$tmpdir"' EXIT
fail=0
passed=0

for src in "$SCRIPT_DIR"/tms320c6713/asm/*.c; do
    name="$(basename "$src" .c)"
    bin="$tmpdir/$name.bin"
    if ! "$RCC" --target=tms320c6713 --format=raw --out="$bin" "$src" >"$tmpdir/$name.log" 2>&1; then
        echo "FAIL asm/$name: compile error"
        sed 's/^/    /' "$tmpdir/$name.log"
        fail=1
        continue
    fi
    if grep -q '^// EXPECT_BYTES:' "$src"; then
        if ! found="$(grep -h '^// EXPECT_BYTES:' "$src" | sed 's#^// EXPECT_BYTES:##' | python3 -I -c '
import sys
image = open(sys.argv[1], "rb").read()
for n, line in enumerate(sys.stdin, 1):
    expected = bytes(int(b, 16) for b in line.split())
    if image.find(expected) < 0:
        print(f"EXPECT_BYTES line {n} not found in the {len(image)}-byte image")
        sys.exit(1)
' "$bin")"; then
            echo "FAIL asm/$name: $found"
            fail=1
            continue
        fi
    fi
    want="$(grep -m1 -oE '^// EXPECT: *-?[0-9]+' "$src" | grep -oE '\-?[0-9]+$')"
    got="$(python3 -I "$SCRIPT_DIR/tms320c6713_sim.py" "$bin" 2>&1 | head -1)"
    if [ -z "$want" ] || [ "$got" != "$want" ]; then
        echo "FAIL asm/$name: expected ${want:-<no EXPECT line>}, got $got"
        fail=1
        continue
    fi
    echo "PASS asm/$name (result=$got)"
    passed=$((passed + 1))
done

for src in "$SCRIPT_DIR"/tms320c6713/asm_errors/*.c; do
    name="$(basename "$src" .c)"
    want="$(grep -m1 '^// EXPECT_ERROR:' "$src" | sed 's#^// EXPECT_ERROR: *##')"
    text="$(grep -m1 '^// EXPECT_ERROR_TEXT:' "$src" | sed 's#^// EXPECT_ERROR_TEXT: *##')"
    line="$(grep -m1 '^// EXPECT_ERROR_LINE:' "$src" | grep -oE '[0-9]+')"
    out="$tmpdir/$name.bin"
    if "$RCC" --target=tms320c6713 --format=raw --out="$out" "$src" >"$tmpdir/$name.log" 2>&1; then
        echo "FAIL asm_errors/$name: compiled successfully"
        fail=1
        continue
    fi
    if [ -e "$out" ]; then
        echo "FAIL asm_errors/$name: an output file was written despite the error"
        fail=1
        continue
    fi
    if ! grep -qF "line $line:" "$tmpdir/$name.log" || ! grep -qF "$want" "$tmpdir/$name.log" ||
            ! grep -qF "$text" "$tmpdir/$name.log"; then
        echo "FAIL asm_errors/$name: expected 'line $line:', '$want' and \"$text\" in:"
        sed 's/^/    /' "$tmpdir/$name.log"
        fail=1
        continue
    fi
    echo "PASS asm_errors/$name"
    passed=$((passed + 1))
done

# Manifest entries from C. Encodings are batched 64 to a C file (each entry is its own line of
# one asm block, so every word's position in the image is independent of the others); REJECT
# entries get a C file each.
if ! python3 -I - "$SCRIPT_DIR/isa/tms320c6713.txt" "$tmpdir" "$RCC" <<'PY'; then
import os
import re
import struct
import subprocess
import sys

manifest, tmp, rcc = sys.argv[1:4]
accept, reject = [], []
for raw in open(manifest):
    raw = raw.rstrip("\n")
    if not raw.strip() or raw.lstrip().startswith("#"):
        continue
    parts = raw.split(" | ")
    lines = [p.strip() for p in parts[3:-1]]
    last = parts[-1].strip()
    if last.startswith("REJECT "):
        reject.append((lines, last[7:], raw))
        continue
    text = " ".join(lines)
    if ":" in re.sub(r"[ab]\d+:[ab]\d+", "", text) or re.search(r"\b(org|db|dh|dw)\b|=", text):
        continue
    words = [int(w, 16) for w in last.split()]
    accept.append((lines, words, raw))

failures = 0
for start in range(0, len(accept), 64):
    batch = accept[start:start + 64]
    src = os.path.join(tmp, f"manifest_{start}.c")
    with open(src, "w") as f:
        f.write("int main() {\n    asm {\n")
        for lines, _, _ in batch:
            for l in lines:
                f.write(f"        {l}\n")
        f.write("    }\n    return 0;\n}\n")
    out = os.path.join(tmp, f"manifest_{start}.bin")
    p = subprocess.run([rcc, "--target=tms320c6713", "--format=raw", f"--out={out}", src],
                       capture_output=True, text=True)
    if p.returncode != 0:
        print(f"FAIL manifest batch {start}: {p.stderr.strip()}")
        failures += 1
        continue
    image = open(out, "rb").read()
    seq = b"".join(struct.pack("<I", w) for _, words, _ in batch for w in words)
    if image.find(seq) < 0:
        for lines, words, raw in batch:
            if image.find(b"".join(struct.pack("<I", w) for w in words)) < 0:
                print(f"FAIL manifest entry not in the image: {raw}")
                failures += 1
                break
        else:
            print(f"FAIL manifest batch {start}: entries are present but not contiguous")
            failures += 1

for i, (lines, message, raw) in enumerate(reject):
    if any(l.endswith(":") for l in lines) and len(lines) == 1:
        continue
    src = os.path.join(tmp, f"reject_{i}.c")
    with open(src, "w") as f:
        f.write("int main() {\n    asm {\n")
        for l in lines:
            f.write(f"        {l}\n")
        f.write("    }\n    return 0;\n}\n")
    out = os.path.join(tmp, f"reject_{i}.bin")
    p = subprocess.run([rcc, "--target=tms320c6713", "--format=raw", f"--out={out}", src],
                       capture_output=True, text=True)
    if p.returncode == 0 or os.path.exists(out) or message not in p.stderr or "line " not in p.stderr:
        print(f"FAIL manifest REJECT from C: {raw}\n    {p.stderr.strip()}")
        failures += 1

print(f"manifest from C: {len(accept)} encodings, {len(reject)} rejections checked, {failures} failures")
sys.exit(1 if failures else 0)
PY
    fail=1
else
    passed=$((passed + 1))
fi

echo "$passed passed"
exit $fail
