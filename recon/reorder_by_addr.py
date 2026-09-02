#!/usr/bin/env python3
"""reorder_by_addr.py SRC.c [SRC.c ...] - sort a module's functions into the
order the original program has them in.

A bsr/bra to a function in the SAME object file is resolved by the assembler,
so its displacement is a plain constant in the code rather than a relocated
field the measure can mask.  Two functions can therefore be byte-identical in
every way that we control and still differ, purely because the callee sits at
a different offset in the object.  Emitting each module's functions in the
original's address order removes that difference.

The rewrite is a pure permutation of whole function blocks: a block runs from
the line after the previous function's closing brace (so a function's leading
comment travels with it) to its own closing brace, and everything before the
first definition and after the last is left alone.  The script checks that the
file's multiset of lines is unchanged before writing.
"""
import json, os, pickle, re, sys

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
NAME_MAP = json.load(open(os.path.join(REPO, "recon", "name_map.json")))
ADDR = {f["name"]: int(f["addr"], 16)
        for f in json.load(open(os.path.join(REPO, "recon",
                                             "ghidra_export.json")))["functions"]}

DEF = re.compile(r'[A-Za-z_][\w ]*?[ \t\*]([a-z_]\w+)\s*\(')


def _code(line, state):
    """the part of `line` outside comments and literals, for brace counting"""
    s = re.sub(r'"(\\.|[^"\\])*"', '', line)
    s = re.sub(r"'(\\.|[^'\\])*'", '', s)
    s = re.sub(r'/\*.*?\*/', '', s)
    if state["in"]:
        s = s[s.index('*/') + 2:] if '*/' in s else ''
        state["in"] = '*/' not in line
    if '/*' in s:
        s = s[:s.index('/*')]
        state["in"] = True
    return s


def find_defs(lines):
    """(line index, name) for every top-level function definition"""
    out, depth, st = [], 0, {"in": False}
    for i, line in enumerate(lines):
        stripped = line.lstrip()
        if depth == 0 and not st["in"] and not stripped.startswith(('#', '/', '*')):
            m = DEF.match(line)
            if m:
                out.append((i, m.group(1)))
        depth += _code(line, st).count('{') - _code(line, st).count('}')
    return out


def end_of(lines, i):
    depth, seen, st = 0, False, {"in": False}
    for j in range(i, len(lines)):
        c = _code(lines[j], st)
        depth += c.count('{') - c.count('}')
        if '{' in c:
            seen = True
        if seen and depth == 0:
            return j
    raise SystemExit("unterminated function starting at line %d" % (i + 1))


def reorder(path):
    lines = open(path).readlines()
    # A last line with no trailing newline would fuse with whatever follows it
    # once the block moves, so normalise before splitting anything.
    if lines and not lines[-1].endswith('\n'):
        lines[-1] += '\n'
    defs = find_defs(lines)
    if len(defs) < 2:
        return "skipped (fewer than two functions)"
    blocks, prev_end = [], None
    for k, (i, name) in enumerate(defs):
        e = end_of(lines, i)
        beg = i if k == 0 else prev_end + 1
        blocks.append((beg, e, name))
        prev_end = e

    # A function the original does not have (a helper it writes inline at each
    # use site) has no address to sort by.  Anchor it just after the nearest
    # preceding function that does have one, so it keeps its place in the file
    # instead of blocking the whole module from being reordered.
    keys, last = [], None
    for _, _, name in blocks:
        a = ADDR.get(NAME_MAP.get(name, name))
        if a is None:
            if last is None:                 # nothing mapped yet: keep it first
                keys.append((-1, len(keys)))
                continue
            keys.append((last, len(keys)))
        else:
            last = a
            keys.append((a, len(keys)))

    head, tail = lines[:blocks[0][0]], lines[blocks[-1][1] + 1:]
    segs = sorted((keys[k], ''.join(lines[b:e + 1]))
                  for k, (b, e, _) in enumerate(blocks))
    out = ''.join(head) + ''.join(s for _, s in segs) + ''.join(tail)

    if sorted(out.splitlines(True)) != sorted(lines):
        return "REFUSED (rewrite would not be a pure permutation)"
    if out == ''.join(lines):
        return "already in address order"
    open(path, 'w').write(out)
    return "reordered %d functions" % len(blocks)


if __name__ == "__main__":
    for p in sys.argv[1:]:
        print("%-24s %s" % (os.path.basename(p), reorder(p)))
