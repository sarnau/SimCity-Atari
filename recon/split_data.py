#!/usr/bin/env python3
"""split_data.py - split src/data.c into size-bounded parts (data.c + data2.c ...).

The 1990-era Sozobon LD cannot link a single object bigger than ~80 KB, and data.c's
initializers (two 320x256 screen bitmaps + the pointer/number tables) assemble to a
~270 KB object.  This splits the DATA-segment definitions across several .c files, each
compiling to a small enough .o, without changing any bytes: every global keeps its
definition (moved verbatim), and cross-file references resolve through the externs in
simcity.h at link time.

Idempotent: re-merges any existing data<N>.c back into data.c first, then re-splits, so
you can re-run it (e.g. after regenerating data.c) or tune CAP freely.

Usage:  python3 recon/split_data.py            (run from repo root)
"""
import os, re, glob

SRC = "src"
BASE = os.path.join(SRC, "data.c")
# Sozobon LD also caps the number of object modules (~46 incl. libraries), so keep the part
# count small: CAP is high enough that data.c splits into ~4 parts, each still a small .o
# (the two 320x256 pixel arrays land in their own parts at ~82 KB each).
CAP = 130000                     # max source bytes per normal part (-> ~55 KB .o each)
GIANT = 100000                   # a single def larger than this gets its own file

def strip_for_scan(t):
    """blank out comments and string/char literals so brace/`;` scanning is safe."""
    out = []
    i, n = 0, len(t)
    while i < n:
        c = t[i]
        if c == '/' and i + 1 < n and t[i+1] == '*':
            j = t.find('*/', i + 2); j = n if j < 0 else j + 2
            out.append(' ' * (j - i)); i = j
        elif c == '/' and i + 1 < n and t[i+1] == '/':
            j = t.find('\n', i); j = n if j < 0 else j
            out.append(' ' * (j - i)); i = j
        elif c in '"\'':
            j = i + 1
            while j < n and t[j] != c:
                j += 2 if t[j] == '\\' else 1
            j = min(j + 1, n)
            out.append(' ' * (j - i)); i = j
        else:
            out.append(c); i += 1
    return ''.join(out)

def parse(path):
    """return (preamble, [definition strings]) for a data*.c file."""
    t = open(path).read()
    scan = strip_for_scan(t)
    lines = t.split('\n')
    # preamble = leading comment/#include block up to the first real definition line
    fd = 0
    for i, l in enumerate(lines):
        s = l.strip()
        if s and not s.startswith(('#', '/*', '*', '//')) and re.match(r'^[A-Za-z_]', l):
            fd = i; break
    off = sum(len(l) + 1 for l in lines[:fd])
    pre = '\n'.join(lines[:fd])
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
    return pre, defs

def main():
    # re-merge: base defs + any existing data<N>.c defs (in numeric order)
    pre, defs = parse(BASE)
    parts = sorted(glob.glob(os.path.join(SRC, "data[0-9].c")) + glob.glob(os.path.join(SRC, "data[0-9][0-9].c")),
                   key=lambda p: int(re.search(r'data(\d+)\.c', p).group(1)))
    for p in parts:
        defs += parse(p)[1]
        os.remove(p)

    # LD caps BOTH per-object size and the module count, so: pull each "giant" def (a huge
    # single array, e.g. a 320x256 screen bitmap) into its own file, and pack all the normal
    # defs into as few files as possible under CAP.  Giants go last so the normals stay
    # contiguous -> the fewest files (here: 2 normal + 2 giant = 4 data parts).
    giants = [d for d in defs if len(d) > GIANT]
    normal = [d for d in defs if len(d) <= GIANT]
    bins, cur, cur_sz = [], [], 0
    for d in normal:
        if cur and cur_sz + len(d) > CAP:
            bins.append(cur); cur, cur_sz = [], 0
        cur.append(d); cur_sz += len(d)
    if cur:
        bins.append(cur)
    bins += [[g] for g in giants]            # one file per giant, appended after the normals

    for k, b in enumerate(bins):
        path = BASE if k == 0 else os.path.join(SRC, "data%d.c" % (k + 1))
        header = pre if k == 0 else \
            "/* data%d.c: part %d of the split DATA-segment globals (see recon/split_data.py). */\n" \
            "#include \"../include/simcity.h\"\n" % (k + 1, k + 1)
        open(path, "w").write(header + "\n\n" + "\n\n".join(b) + "\n")
    names = ["data"] + ["data%d" % (k + 1) for k in range(1, len(bins))]
    print("split %d defs into %d files: %s" % (len(defs), len(bins), ", ".join(names)))
    print("module list:", " ".join(names))

if __name__ == "__main__":
    main()
