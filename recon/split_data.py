#!/usr/bin/env python3
"""split_data.py - carve the oversized single arrays out of src/data.c into their own files.

The 1990-era Sozobon LD used by the runnable build (tools/stemu/link.sh) caps both the
per-object size (~80-270 KB) and the module count (~46). data.c's initializers (the two
320x256 screen bitmaps + the number/pointer tables) assemble to a ~270 KB object that LD
rejects. This moves each "giant" single array (a screen bitmap) into its own file named
after the array (e.g. title_screen_pixels -> title_screen.c), leaving the tables in data.c
(~110 KB .o, which links). No bytes change: every global keeps its definition verbatim and
cross-file references resolve through the simcity.h externs at link time.

Idempotent: re-merges its own carved files (marked in their header) back into data.c first,
then re-splits - so it is safe to re-run, e.g. after regenerating data.c with gen_data.py.
data_bss.c / data_art.c are separate modules and are never touched.

Usage:  python3 recon/split_data.py            (run from repo root)
"""
import os, re, glob

SRC = "src"
BASE = os.path.join(SRC, "data.c")
MARKER = "split-data part (recon/split_data.py)"
CAP = 400000                     # max source bytes of the tables file (they fit in one today)
GIANT = 100000                   # a single def larger than this is carved into its own file

def strip_for_scan(t):
    """blank out comments and string/char literals so brace/`;` scanning is safe."""
    out, i, n = [], 0, len(t)
    while i < n:
        c = t[i]
        if c == '/' and i + 1 < n and t[i+1] == '*':
            j = t.find('*/', i + 2); j = n if j < 0 else j + 2
        elif c == '/' and i + 1 < n and t[i+1] == '/':
            j = t.find('\n', i); j = n if j < 0 else j
        elif c in '"\'':
            j = i + 1
            while j < n and t[j] != c:
                j += 2 if t[j] == '\\' else 1
            j = min(j + 1, n)
        else:
            out.append(c); i += 1; continue
        out.append(' ' * (j - i)); i = j
    return ''.join(out)

def parse(path):
    """return (preamble, [definition strings]) for a data*.c file."""
    t = open(path).read()
    scan = strip_for_scan(t)
    lines = t.split('\n')
    fd = 0
    for i, l in enumerate(lines):
        if l.strip() and not l.lstrip().startswith(('#', '/*', '*', '//')) and re.match(r'^[A-Za-z_]', l):
            fd = i; break
    off = sum(len(l) + 1 for l in lines[:fd])
    body, sbody = t[off:], scan[off:]
    defs, start, depth = [], 0, 0
    for i, c in enumerate(sbody):
        if c in '{([':
            depth += 1
        elif c in '})]':
            depth -= 1
        elif c == ';' and depth == 0:
            d = body[start:i+1].strip()
            if d:
                defs.append(d)
            start = i + 1
    return '\n'.join(lines[:fd]), defs

def giant_filename(defn, taken):
    """derive a source filename from a giant array's variable name (strip generic suffixes)."""
    m = re.search(r'\b([A-Za-z_]\w*)\s*\[', defn)
    root = re.sub(r'_(pixels|pix|data|table|tab|bitmap|img|array)$', '', m.group(1))
    name = root
    if name[:8] in taken:                       # keep the 8.3 prefix unique for the Atari build
        name = (root + "_x")[:8]
    taken.add(name[:8])
    return name + ".c"

def main():
    # re-merge: data.c's defs + every carved file's defs (identified by MARKER), in file order
    pre, defs = parse(BASE)
    for p in sorted(glob.glob(os.path.join(SRC, "*.c"))):
        if os.path.abspath(p) == os.path.abspath(BASE):
            continue
        base = os.path.basename(p)
        legacy = re.match(r'data\d+\.c$', base)     # migrate the old numeric split (data2.c, data3.c, ...)
        if legacy or MARKER in open(p).read(400):
            defs += parse(p)[1]
            os.remove(p)

    giants = [d for d in defs if len(d) > GIANT]
    normal = [d for d in defs if len(d) <= GIANT]

    # tables -> data.c (packed under CAP; a second table file would be data_tbl2.c, not needed today)
    taken = {"data", "data_bss", "data_art"}
    written = []
    bins, cur, sz = [], [], 0
    for d in normal:
        if cur and sz + len(d) > CAP:
            bins.append(cur); cur, sz = [], 0
        cur.append(d); sz += len(d)
    if cur:
        bins.append(cur)
    for k, b in enumerate(bins):
        path = BASE if k == 0 else os.path.join(SRC, "data_tbl%d.c" % (k + 1))
        if k == 0:
            open(path, "w").write(pre + "\n\n" + "\n\n".join(b) + "\n")
            written.append("data")
        else:
            open(path, "w").write("/* %s: overflow DATA-segment tables. */\n#include \"../include/simcity.h\"\n\n\n"
                                  % MARKER + "\n\n".join(b) + "\n"); taken.add("data_tbl"); written.append("data_tbl%d" % (k + 1))

    # each giant screen bitmap -> its own file, named after the array
    for g in giants:
        fn = giant_filename(g, taken)
        open(os.path.join(SRC, fn), "w").write(
            "/* %s\n   The %s bitmap, carved out of data.c: a single large array whose object\n"
            "   would push data.c over Sozobon LD's per-object size limit. */\n"
            "#include \"../include/simcity.h\"\n\n\n" % (MARKER, fn[:-2]) + g + "\n")
        written.append(fn[:-2])

    print("wrote %d files: %s" % (len(written), ", ".join(written)))
    print("CMODULES data line:", " ".join(written))

if __name__ == "__main__":
    main()
