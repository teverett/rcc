#!/usr/bin/env python3
"""Checks tests/isa/parrotvm.txt against src/codegen/parrotvm/ParrotOpTable.inc and, when one
is available, against Parrot's own src/ops/core_ops.c.

Both files list Parrot 8.2.0's core op variants; this checks they hold the same variants with the
same opcode numbers and operand kinds. With a core_ops.c (argument 1, or $PARROT_SRC/src/ops/
core_ops.c), every op number, full name and operand signature is re-derived from Parrot's
core_op_info_table. Without one, that part is skipped.

Usage: tests/parrotvm_ops_manifest_test.py [path/to/core_ops.c]
"""

import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
MANIFEST = os.path.join(HERE, "isa", "parrotvm.txt")
TABLE = os.path.join(HERE, "..", "src", "codegen", "parrotvm", "ParrotOpTable.inc")

KIND = {"I": "I", "N": "N", "S": "S", "P": "P", "IC": "i", "NC": "n", "SC": "s", "PC": "p", "K": "K",
        "KC": "k", "KI": "J", "KIC": "j", "LABEL": "L"}
CORE_TY = {"PARROT_ARG_I": "I", "PARROT_ARG_N": "N", "PARROT_ARG_S": "S", "PARROT_ARG_P": "P",
           "PARROT_ARG_IC": "IC", "PARROT_ARG_NC": "NC", "PARROT_ARG_SC": "SC", "PARROT_ARG_PC": "PC",
           "PARROT_ARG_K": "K", "PARROT_ARG_KC": "KC", "PARROT_ARG_KI": "KI", "PARROT_ARG_KIC": "KIC"}
CORE_DIR = {"PARROT_ARGDIR_IN": "in", "PARROT_ARGDIR_OUT": "out", "PARROT_ARGDIR_INOUT": "inout"}


def load_manifest():
    rows = {}
    for line in open(MANIFEST):
        if not line.strip() or line.startswith("#"):
            continue
        full, num, sig, example, status = [f.strip() for f in line.split("|")]
        rows[full] = (int(num), sig, example, status)
    return rows


def load_table():
    rows = {}
    for m in re.finditer(r'\{"([^"]+)", "([^"]+)", (\d+), "([^"]*)"\}', open(TABLE).read()):
        rows[m.group(1)] = (m.group(2), int(m.group(3)), m.group(4))
    return rows


def sig_kinds(sig):
    if sig == "-":
        return ""
    out = ""
    for part in sig.split(", "):
        _, kind = part.split(" ")
        out += KIND[kind]
    return out


def load_core(path):
    src = open(path).read()
    body = re.search(r"core_op_info_table\[\d+\] = \{(.*?)\n\};", src, re.S).group(1)
    ents = re.findall(r'\{ /\* (\d+) \*/\s*"([^"]*)",\s*"([^"]*)",\s*"([^"]*)",\s*([^,]+),\s*(\d+),\s*'
                      r"\{([^}]*)\},\s*\{([^}]*)\},\s*\{([^}]*)\}", body)
    rows = {}
    for num, name, full, _func, _jump, cnt, types, dirs, labels in ents:
        n = int(cnt) - 1
        tys = [CORE_TY[t.strip()] for t in types.split(",")][:n] if n else []
        ds = [CORE_DIR[d.strip()] for d in dirs.split(",")][:n] if n else []
        ls = [int(x) for x in labels.split(",")][:n] if n else []
        sig = ", ".join("%s %s" % (d, "LABEL" if lab and t == "IC" else t) for t, d, lab in zip(tys, ds, ls)) or "-"
        rows[full] = (int(num), name, sig)
    return rows


def main():
    failures = 0
    manifest = load_manifest()
    table = load_table()
    for full, (num, sig, _ex, _st) in manifest.items():
        if full not in table:
            print("FAIL %s: in the manifest but not in ParrotOpTable.inc" % full)
            failures += 1
            continue
        name, tnum, kinds = table[full]
        if tnum != num or kinds != sig_kinds(sig) or not full.startswith(name):
            print("FAIL %s: manifest (%d, %s) disagrees with ParrotOpTable.inc (%d, %s)" % (full, num, sig, tnum, kinds))
            failures += 1
    for full in table:
        if full not in manifest:
            print("FAIL %s: in ParrotOpTable.inc but not in the manifest" % full)
            failures += 1
    print("%s manifest entries checked against ParrotOpTable.inc" % len(manifest))

    core = sys.argv[1] if len(sys.argv) > 1 else None
    if core is None and os.environ.get("PARROT_SRC"):
        core = os.path.join(os.environ["PARROT_SRC"], "src", "ops", "core_ops.c")
    if core and os.path.isfile(core):
        ops = load_core(core)
        for full, (num, name, sig) in ops.items():
            if full not in manifest:
                print("FAIL %s: in core_ops.c but not in the manifest" % full)
                failures += 1
                continue
            mnum, msig, _ex, _st = manifest[full]
            if mnum != num or msig != sig:
                print("FAIL %s: core_ops.c says (%d, %s), manifest says (%d, %s)" % (full, num, sig, mnum, msig))
                failures += 1
        for full in manifest:
            if full not in ops:
                print("FAIL %s: in the manifest but not in core_ops.c" % full)
                failures += 1
        print("%d core ops checked against %s" % (len(ops), core))
    else:
        print("SKIP core_ops.c check (pass its path or set PARROT_SRC)")
    if failures:
        print("%d failure(s)" % failures)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
