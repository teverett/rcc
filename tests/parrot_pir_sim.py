#!/usr/bin/env python3
"""Runs the PIR that rcc's parrotvm target emits.

No `parrot` binary is available to the test suite (Parrot's last release, 8.2.0, is no longer
packaged), so this interprets the subset of PIR that ParrotVmCodegen generates, plus the
integer, branch and output ops an asm { } block may use. Op semantics follow Parrot 8.2.0's
src/ops/*.ops: INTVAL is 64-bit; `div` truncates and throws on a zero divisor; `mod` rounds
toward negative infinity and returns the dividend for a zero divisor; `shl`/`shr` follow
bit.ops' bit_shift_left() macro (a count of 64 or more gives 0, `shr` is arithmetic); `lsr`
shifts the value as unsigned; `isgt`/`isge`/`gt`/`ge` behave as IMCC's operand-swapped
`islt`/`isle`/`lt`/`le`. An op outside that subset is an error, never silently skipped.

Usage: parrot_pir_sim.py [--print-exit] file.pir
The process exits with the status `exit` was given (its low byte, as on a real OS); with
--print-exit the full 64-bit value is also printed as the last stdout line, `exit=<n>`.
"""

import re
import sys

MASK = (1 << 64) - 1
STEP_LIMIT = 50_000_000


class SimError(Exception):
    pass


class Exit(Exception):
    def __init__(self, status):
        self.status = status


def wrap(v):
    v &= MASK
    return v - (1 << 64) if v >> 63 else v


def shift_left(n, bits):
    if bits >= 64:
        return 0
    if bits >= 0:
        return wrap(n << bits)
    if bits > -64:
        return n >> -bits
    return 0


def tdiv(a, b):
    if b == 0:
        raise SimError("Divide by zero")
    q = abs(a) // abs(b)
    return wrap(q if (a < 0) == (b < 0) else -q)


def fmod(a, b):
    if b == 0:
        return a
    return wrap(a - b * (a // b))


REG = re.compile(r"^\$([INSP])(\d+)$")
INT = re.compile(r"^[+-]?(0[xX][0-9a-fA-F]+|0[bB][01]+|0[oO][0-7]+|\d+)$")
FLOAT = re.compile(r"^[+-]?((\d+\.\d*|\.\d+)([eE][+-]?\d+)?|\d+[eE][+-]?\d+)$")
IDENT = re.compile(r"^[A-Za-z_][A-Za-z0-9_]*$")


def parse_int(t):
    s = t.lstrip("+-")
    neg = t.startswith("-")
    if s[:2].lower() == "0x":
        v = int(s[2:], 16)
    elif s[:2].lower() == "0b":
        v = int(s[2:], 2)
    elif s[:2].lower() == "0o":
        v = int(s[2:], 8)
    else:
        v = int(s, 10)
    return wrap(-v if neg else v)


def unquote(t):
    if t[0] == "'":
        return t[1:-1]
    return bytes(t[1:-1], "utf-8").decode("unicode_escape")


def split_args(text):
    out, cur, quote, depth = [], "", None, 0
    i = 0
    while i < len(text):
        c = text[i]
        if quote:
            cur += c
            if c == "\\" and quote == '"' and i + 1 < len(text):
                cur += text[i + 1]
                i += 1
            elif c == quote:
                quote = None
        elif c in "'\"":
            quote = c
            cur += c
        elif c == "[":
            depth += 1
            cur += c
        elif c == "]":
            depth -= 1
            cur += c
        elif c == "," and depth == 0:
            out.append(cur.strip())
            cur = ""
        else:
            cur += c
        i += 1
    if cur.strip():
        out.append(cur.strip())
    return out


class Array:
    def __init__(self, kind):
        self.kind = kind
        self.items = []

    def resize(self, n):
        if n < 0:
            raise SimError("%s: negative size" % self.kind)
        fill = 0 if self.kind == "ResizableIntegerArray" else None
        if n < len(self.items):
            del self.items[n:]
        else:
            self.items.extend([fill] * (n - len(self.items)))

    def get(self, i):
        if i < 0 or i >= len(self.items):
            raise SimError("%s: index %d out of bounds (size %d)" % (self.kind, i, len(self.items)))
        return self.items[i]

    def set(self, i, v):
        if i < 0:
            raise SimError("%s: negative index %d" % (self.kind, i))
        if i >= len(self.items):
            self.resize(i + 1)
        self.items[i] = wrap(v) if self.kind == "ResizableIntegerArray" else v


class Sub:
    def __init__(self, name, is_main):
        self.name = name
        self.is_main = is_main
        self.params = []
        self.locals = {}
        self.code = []
        self.labels = {}


def parse(text):
    subs = {}
    cur = None
    for lineno, raw in enumerate(text.splitlines(), 1):
        line = raw
        quote = None
        for i, c in enumerate(raw):
            if quote:
                if c == quote:
                    quote = None
            elif c in "'\"":
                quote = c
            elif c == "#":
                line = raw[:i]
                break
        line = line.strip()
        if not line:
            continue
        m = re.match(r"^\.sub\s+'([^']+)'\s*(:main)?$", line)
        if m:
            cur = Sub(m.group(1), bool(m.group(2)))
            if cur.name in subs:
                raise SimError("line %d: sub '%s' defined twice" % (lineno, cur.name))
            subs[cur.name] = cur
            continue
        if cur is None:
            raise SimError("line %d: code outside a .sub: %s" % (lineno, line))
        if line == ".end":
            cur = None
            continue
        m = re.match(r"^([A-Za-z_][A-Za-z0-9_]*):\s*(.*)$", line)
        if m:
            if m.group(1) in cur.labels:
                raise SimError("line %d: label '%s' already defined" % (lineno, m.group(1)))
            cur.labels[m.group(1)] = len(cur.code)
            line = m.group(2).strip()
            if not line:
                continue
        m = re.match(r"^\.param\s+int\s+([A-Za-z_]\w*)$", line)
        if m:
            cur.params.append(m.group(1))
            cur.locals[m.group(1)] = "I"
            continue
        m = re.match(r"^\.local\s+(int|num|string|pmc)\s+([A-Za-z_]\w*)$", line)
        if m:
            cur.locals[m.group(2)] = {"int": "I", "num": "N", "string": "S", "pmc": "P"}[m.group(1)]
            continue
        cur.code.append((lineno, line))
    if cur is not None:
        raise SimError("missing .end for sub '%s'" % cur.name)
    for sub in subs.values():
        for lineno, line in sub.code:
            for target in re.findall(r"\bgoto\s+([A-Za-z_]\w*)$", line):
                if target not in sub.labels:
                    raise SimError("line %d: label '%s' not defined in sub '%s'" % (lineno, target, sub.name))
    return subs


class Machine:
    def __init__(self, subs, out):
        self.subs = subs
        self.globals = {}
        self.out = out
        self.steps = 0

    def run(self):
        mains = [s for s in self.subs.values() if s.is_main]
        if not mains:
            raise SimError("no :main sub")
        for name in self.subs:
            self.globals[name] = ("Sub", name)
        self.call(mains[0], [])

    def call(self, sub, args):
        if len(args) != len(sub.params):
            raise SimError("too %s positional arguments: '%s' takes %d, got %d" %
                           ("few" if len(args) < len(sub.params) else "many", sub.name, len(sub.params), len(args)))
        regs = dict(zip(sub.params, args))
        pc = 0
        code = sub.code
        while pc < len(code):
            self.steps += 1
            if self.steps > STEP_LIMIT:
                raise SimError("step limit exceeded")
            lineno, line = code[pc]
            pc += 1
            try:
                r = self.step(sub, regs, line)
            except SimError as e:
                raise SimError("line %d (%s): %s" % (lineno, line, e))
            if r is None:
                continue
            kind, val = r
            if kind == "jump":
                if val not in sub.labels:
                    raise SimError("line %d: label '%s' not defined in sub '%s'" % (lineno, val, sub.name))
                pc = sub.labels[val]
            elif kind == "return":
                return val
        return None

    def kind_of(self, sub, t):
        m = REG.match(t)
        if m:
            return m.group(1)
        if t in sub.locals:
            return sub.locals[t]
        raise SimError("unknown register or local '%s'" % t)

    def read(self, sub, regs, t):
        t = t.strip()
        if REG.match(t) or t in sub.locals:
            if t not in regs:
                k = self.kind_of(sub, t)
                return {"I": 0, "N": 0.0, "S": "", "P": None}[k]
            return regs[t]
        if INT.match(t):
            return parse_int(t)
        if FLOAT.match(t):
            return float(t)
        if t[:1] in "'\"" and t[-1:] == t[:1]:
            return unquote(t)
        m = re.match(r"^(\S+)\[(.+)\]$", t)
        if m:
            agg = self.read(sub, regs, m.group(1))
            if not isinstance(agg, Array):
                raise SimError("keyed read of a non-array '%s'" % m.group(1))
            return agg.get(self.read(sub, regs, m.group(2)))
        raise SimError("bad operand '%s'" % t)

    def write(self, sub, regs, t, v):
        t = t.strip()
        m = re.match(r"^(\S+)\[(.+)\]$", t)
        if m:
            agg = self.read(sub, regs, m.group(1))
            if not isinstance(agg, Array):
                raise SimError("keyed write to a non-array '%s'" % m.group(1))
            agg.set(self.read(sub, regs, m.group(2)), v)
            return
        k = self.kind_of(sub, t)
        if k == "I":
            if not isinstance(v, int):
                raise SimError("int register '%s' given %r" % (t, v))
            regs[t] = wrap(v)
        elif k == "N":
            regs[t] = float(v)
        elif k == "S":
            regs[t] = v if isinstance(v, str) else str(v)
        else:
            cur = regs.get(t)
            if isinstance(v, int) and isinstance(cur, Array):
                cur.resize(v)
            else:
                regs[t] = v

    def do_call(self, sub, regs, name_or_reg, argtext):
        args = [self.read(sub, regs, a) for a in split_args(argtext)]
        if name_or_reg.startswith("'"):
            target = name_or_reg[1:-1]
        else:
            pmc = self.read(sub, regs, name_or_reg)
            if not (isinstance(pmc, tuple) and pmc[0] == "Sub"):
                raise SimError("invoking a non-Sub '%s'" % name_or_reg)
            target = pmc[1]
        if target not in self.subs:
            raise SimError("Could not find sub %s" % target)
        return self.call(self.subs[target], args)

    def step(self, sub, regs, line):
        m = re.match(r"^(if|unless)\s+(\S+)\s+goto\s+(\w+)$", line)
        if m:
            v = self.read(sub, regs, m.group(2))
            if bool(v) == (m.group(1) == "if"):
                return ("jump", m.group(3))
            return None
        m = re.match(r"^goto\s+(\w+)$", line)
        if m:
            return ("jump", m.group(1))
        m = re.match(r"^\.return\s*\((.*)\)$", line)
        if m:
            args = split_args(m.group(1))
            return ("return", self.read(sub, regs, args[0]) if args else None)
        m = re.match(r"^('[^']+'|\$P\d+)\((.*)\)$", line)
        if m:
            self.do_call(sub, regs, m.group(1), m.group(2))
            return None
        m = re.match(r"^(\S+)\s*=\s*(.+)$", line)
        if m:
            target, rhs = m.group(1), m.group(2).strip()
            c = re.match(r"^('[^']+'|\$P\d+)\((.*)\)$", rhs)
            if c:
                v = self.do_call(sub, regs, c.group(1), c.group(2))
                if v is None:
                    raise SimError("too few returns: '%s' returned nothing" % c.group(1))
                self.write(sub, regs, target, v)
                return None
            c = re.match(r"^new\s+\[?'(\w+)'\]?$", rhs)
            if c:
                if c.group(1) not in ("ResizableIntegerArray", "ResizablePMCArray"):
                    raise SimError("unsupported PMC type %s" % c.group(1))
                self.write(sub, regs, target, Array(c.group(1)))
                return None
            c = re.match(r"^get_global\s+'([^']+)'$", rhs)
            if c:
                if c.group(1) not in self.globals:
                    raise SimError("no global '%s'" % c.group(1))
                self.write(sub, regs, target, self.globals[c.group(1)])
                return None
            self.write(sub, regs, target, self.read(sub, regs, rhs))
            return None
        m = re.match(r"^([a-z_][a-z_0-9]*)\s*(.*)$", line)
        if not m:
            raise SimError("unrecognized line")
        return self.op(sub, regs, m.group(1), split_args(m.group(2)))

    def op(self, sub, regs, name, a):
        rd = lambda i: self.read(sub, regs, a[i])
        wr = lambda i, v: self.write(sub, regs, a[i], v)
        binops = {
            "add": lambda x, y: x + y, "sub": lambda x, y: x - y, "mul": lambda x, y: x * y,
            "div": tdiv, "mod": fmod, "band": lambda x, y: x & y, "bor": lambda x, y: x | y,
            "bxor": lambda x, y: x ^ y, "shl": shift_left, "shr": lambda x, y: shift_left(x, -y),
            "lsr": lambda x, y: (x & MASK) >> y if 0 <= y < 64 else 0,
        }
        if name in binops:
            f = binops[name]
            if len(a) == 3:
                wr(0, wrap(f(rd(1), rd(2))))
            elif len(a) == 2:
                wr(0, wrap(f(rd(0), rd(1))))
            else:
                raise SimError("%s takes 2 or 3 operands" % name)
            return None
        unops = {"neg": lambda x: -x, "abs": abs, "not": lambda x: 0 if x else 1}
        if name in unops:
            wr(0, wrap(unops[name](rd(1) if len(a) == 2 else rd(0))))
            return None
        if name in ("inc", "dec"):
            wr(0, wrap(rd(0) + (1 if name == "inc" else -1)))
            return None
        cmps = {"eq": lambda x, y: x == y, "ne": lambda x, y: x != y, "lt": lambda x, y: x < y,
                "le": lambda x, y: x <= y, "gt": lambda x, y: x > y, "ge": lambda x, y: x >= y}
        if name.startswith("is") and name[2:] in cmps:
            wr(0, 1 if cmps[name[2:]](rd(1), rd(2)) else 0)
            return None
        if name in cmps:
            return ("jump", a[2]) if cmps[name](rd(0), rd(1)) else None
        if name == "cmp":
            x, y = rd(1), rd(2)
            wr(0, (x > y) - (x < y))
            return None
        if name == "set":
            wr(0, rd(1))
            return None
        if name in ("if", "unless"):
            return ("jump", a[1]) if bool(rd(0)) == (name == "if") else None
        if name == "branch":
            return ("jump", a[0])
        if name == "noop":
            return None
        if name in ("print", "say"):
            v = rd(0)
            self.out.write(("%s" % v) + ("\n" if name == "say" else ""))
            return None
        if name == "exit":
            raise Exit(rd(0))
        if name == "set_global":
            self.globals[unquote(a[0])] = rd(1)
            return None
        raise SimError("op '%s' is not supported by this simulator" % name)


def main(argv):
    print_exit = "--print-exit" in argv
    files = [x for x in argv if not x.startswith("--")]
    if len(files) != 1:
        print(__doc__, file=sys.stderr)
        return 2
    try:
        subs = parse(open(files[0]).read())
        m = Machine(subs, sys.stdout)
        status = 0
        try:
            m.run()
        except Exit as e:
            status = e.status
    except SimError as e:
        sys.stdout.flush()
        print("parrot_pir_sim: %s" % e, file=sys.stderr)
        return 255
    if print_exit:
        print("exit=%d" % status)
    sys.stdout.flush()
    return status & 0xFF


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
