#!/usr/bin/env python3
"""move_data_defs.py <objdir> <lo> <hi> <dest.c> [--apply]

Move the top-level definitions whose original address falls in [lo,hi] out of
the catch-all data files and into <dest.c>, in address order.

Our generated names do not always match the export's - gen_unique_names
reordered words (pixels_pollution_graph vs graph_pollution_pixels) - so a
definition that does not match by name is matched by word multiset.
"""
import importlib.util, os, re, sys

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
objdir, LO, HI, DEST = sys.argv[1], int(sys.argv[2], 16), int(sys.argv[3], 16), sys.argv[4]
APPLY = "--apply" in sys.argv

spec = importlib.util.spec_from_file_location("dl", os.path.join(REPO, "recon", "data_layout.py"))
dl = importlib.util.module_from_spec(spec)
sys.argv = ["data_layout.py", objdir]
spec.loader.exec_module(dl)

ADDR = {n: a for a, n in dl.SYMS}
WORDS = {}
for n, a in ADDR.items():
    WORDS.setdefault(tuple(sorted(n.lower().split("_"))), []).append(n)

DEFRE = re.compile(r'^(?:static\s+)?[A-Za-z_][A-Za-z0-9_]*\s*\**\s*([A-Za-z_][A-Za-z0-9_]*)\s*(?:\[[^\]]*\])*\s*=')


def split_defs(path):
    """[(name, [lines])] plus the leftover lines, preserving order"""
    lines = open(path).read().split("\n")
    out, keep, i, pend = [], [], 0, []
    while i < len(lines):
        m = DEFRE.match(lines[i])
        if not m:
            if lines[i].strip().startswith(("/*", "*", "//")) or not lines[i].strip():
                pend.append(lines[i])
            else:
                keep.extend(pend); pend = []; keep.append(lines[i])
            i += 1
            continue
        start = i
        depth = lines[i].count("{") - lines[i].count("}")
        while depth > 0 or not lines[i].rstrip().endswith(";"):
            i += 1
            if i >= len(lines):
                break
            depth += lines[i].count("{") - lines[i].count("}")
        out.append((m.group(1), pend + lines[start:i + 1], len(keep)))
        pend = []
        i += 1
    keep.extend(pend)
    return out, keep


def addr_of(name):
    if name in ADDR:
        return ADDR[name]
    cand = WORDS.get(tuple(sorted(name.lower().split("_"))), [])
    return ADDR[cand[0]] if len(cand) == 1 else None


moving, rest_of = [], {}
for src in ("data.c", "data_art.c"):
    p = os.path.join(REPO, "src", src)
    defs, keep = split_defs(p)
    take, left = [], []
    for name, text, _ in defs:
        a = addr_of(name)
        if a is not None and LO <= a <= HI:
            take.append((a, name, text))
        else:
            left.append((name, text))
    moving.extend(take)
    rest_of[src] = (left, keep, p, defs)

moving.sort()
print("moving %d definitions into %s:" % (len(moving), DEST))
for a, n, t in moving:
    print("   0x%05x %-34s %3d lines" % (a, n, len(t)))
if not APPLY:
    print("\n(dry run - pass --apply to write)")
    sys.exit()

names = {n for _, n, _ in moving}
blocks = []
for src in ("data.c", "data_art.c"):
    path = os.path.join(REPO, "src", src)
    txt = open(path).read()
    for name, text, _ in split_defs(path)[0]:
        if name in names:
            block = "\n".join(text)
            assert block + "\n" in txt, name
            txt = txt.replace(block + "\n", "", 1)
    open(path, "w").write(txt)
    print("rewrote", path)

dest = os.path.join(REPO, "src", os.path.basename(DEST))
dtxt = open(dest).read()
body = "\n".join("\n".join(t).rstrip("\n") for _, _, t in moving)
MARK = "--after="
after = next((x[len(MARK):] for x in sys.argv if x.startswith(MARK)), None)
if after:
    i = dtxt.index(after) + len(after)
    dtxt = dtxt[:i] + "\n\n" + body + "\n" + dtxt[i:]
else:
    lines = dtxt.split("\n")
    k = max(i for i, l in enumerate(lines) if l.startswith("#include")) + 1
    lines[k:k] = ["", "/* DATA-segment block for this module, in the original's address order. */", body]
    dtxt = "\n".join(lines)
open(dest, "w").write(dtxt)
print("inserted %d definitions into %s" % (len(moving), dest))
