#!/usr/bin/env python3
"""Reorder function definitions within each src/*.c to the ORIGINAL binary's
address order (recon/ghidra_export.json).

The file is split into alternating pinned blocks (header comment, includes,
globals, anything that is not a function definition) and function blocks (an
attached comment run + the K&R definition through its closing brace at column
0).  Only the function blocks are permuted, through the existing slots, so
every global stays where it is declared.  Functions whose original address is
unknown keep their position relative to the previously matched function.

Name resolution: exact export-name match first, then a same-word-multiset
match (catches renames like int_rjust_format vs format_int_rjust).

Usage: python3 recon/reorder_functions.py [--apply]  (default: dry-run report)
"""
import json, re, sys, glob, os

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
APPLY = "--apply" in sys.argv

addr = {f["name"]: int(f["addr"], 16)
        for f in json.load(open(REPO + "/recon/ghidra_export.json"))["functions"]}
by_words = {}
for n, a in addr.items():
    by_words.setdefault(frozenset(n.split('_')), []).append(n)

DEF_RE = re.compile(r'^(?:static\s+)?[A-Za-z_]\w*[\s\*]*\**\s*(\w+)\(([\w\s,]*)\)\s*$')

def parse_blocks(lines):
    """-> list of ('pin'|'fn', name, [lines])"""
    blocks, cur = [], []
    i = 0
    while i < len(lines):
        m = DEF_RE.match(lines[i])
        # a definition must be followed (within its K&R decls) by a '{' line
        isdef = False
        if m and not lines[i].rstrip().endswith(';'):
            j = i + 1
            while j < len(lines) and j - i < 12:
                st = lines[j].strip()
                if st == '{':
                    isdef = True; break
                # K&R param decls / blank forbidden between? allow decls only
                if not re.match(r'^\s*(?:register\s+)?[A-Za-z_][\w\s,\*\[\]]*;\s*(?:/\*.*)?$', lines[j]):
                    break
                j += 1
        if not isdef:
            cur.append(lines[i]); i += 1; continue
        # attach immediately-preceding comment run (no blank line between)
        pre = []
        while cur and (cur[-1].lstrip().startswith(('*', '/*', '*/')) or
                       (cur[-1].strip() == '' and pre and False)):
            pre.insert(0, cur.pop())
        # also grab one leading blank line separator into the function block
        blocks.append(('pin', None, cur)); cur = []
        # find end: closing '}' at column 0
        k = i
        while k < len(lines) and lines[k].rstrip() != '}':
            k += 1
        fn = pre + lines[i:k+1]
        blocks.append(('fn', m.group(1), fn))
        i = k + 1
    blocks.append(('pin', None, cur))
    return blocks

NAME_MAP = {}
_nm = REPO + "/recon/name_map.json"
if os.path.exists(_nm):
    NAME_MAP = json.load(open(_nm))

def resolve(name, module_names):
    if name in addr:
        return addr[name]
    if name in NAME_MAP and NAME_MAP[name] in addr:
        return addr[NAME_MAP[name]]
    cands = by_words.get(frozenset(name.split('_')), [])
    if len(cands) == 1:
        return addr[cands[0]]
    return None

stats = {"files": 0, "reordered_files": 0, "fns": 0, "mapped": 0, "moved": 0}
for path in sorted(glob.glob(REPO + "/src/*.c")):
    base = os.path.basename(path)
    if base.startswith("data"):
        continue
    lines = open(path).read().split("\n")
    blocks = parse_blocks(lines)
    fns = [(bi, b) for bi, b in enumerate(blocks) if b[0] == 'fn']
    if len(fns) < 2:
        continue
    stats["files"] += 1
    stats["fns"] += len(fns)
    # assign sort keys: mapped -> address; unmapped -> previous key + epsilon
    keys = []
    prev = 0.0
    module_names = [b[1] for _, b in fns]
    for _, b in fns:
        a = resolve(b[1], module_names)
        if a is not None:
            stats["mapped"] += 1
            prev = float(a)
            keys.append(prev)
        else:
            prev += 1e-3
            keys.append(prev)
    order = sorted(range(len(fns)), key=lambda k: keys[k])
    if order != list(range(len(fns))):
        stats["reordered_files"] += 1
        stats["moved"] += sum(1 for k, o in enumerate(order) if k != o)
        new_blocks = list(blocks)
        slots = [bi for bi, _ in fns]
        for slot, src_idx in zip(slots, order):
            new_blocks[slot] = fns[src_idx][1]
        out = []
        for b in new_blocks:
            out.extend(b[2])
        if APPLY:
            open(path, "w").write("\n".join(out))
        print("%-22s %d fns, %d moved" % (base, len(fns),
              sum(1 for k, o in enumerate(order) if k != o)))
print(stats, "APPLY" if APPLY else "DRY-RUN")
