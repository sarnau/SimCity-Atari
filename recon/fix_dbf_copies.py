#!/usr/bin/env python3
"""fix_dbf_copies.py <file.SO> - rewrite hcc 1.40's unrolled struct copies
into v121's dbf loop form: the 8-byte local-to-local copy (source walks a0,
dest a1) and the by-value argument push (source walks a1, dest a2 on the
freshly-made stack slot).  Idempotent."""
import re, sys

p = sys.argv[1]
lines = open(p, errors="replace").read().split("\n")
out = []
n = 0
i = 0
LEA = re.compile(r'\tlea\t(.+),(a[01])$')
MOVE = re.compile(r'\tmove\.l\t\(a1\)\+,\(a0\)\+$')
while i < len(lines):
    m0 = LEA.match(lines[i])
    if (m0 and m0.group(2) == 'a0' and i + 3 < len(lines)):
        m1 = LEA.match(lines[i+1])
        if (m1 and m1.group(2) == 'a1' and
                MOVE.match(lines[i+2]) and MOVE.match(lines[i+3])):
            lab = "Ldbf%d" % n
            n += 1
            # hcc puts the destination in a0 and the source in a1.  All seven
            # struct copies in SIMCITY.PRG keep that, EXCEPT when the source is
            # a pointer WITH a displacement - "6(a3)", a member of a pointed-to
            # struct - where the two registers swap.  A plain "(a3)" does not
            # swap: clip_rect_to_bounds copies *rect into a local and the
            # original leaves a0 as the destination.
            src = m1.group(1)
            if re.search(r'-?\d+\(a[0-57-9]\)$', src):
                out.append("\tlea\t%s,a0" % src)
                out.append("\tlea\t%s,a1" % m0.group(1))
                mv = "\tmove.l\t(a0)+,(a1)+"
            else:
                out.append("\tlea\t%s,a0" % m0.group(1))
                out.append("\tlea\t%s,a1" % src)
                mv = "\tmove.l\t(a1)+,(a0)+"
            out.append("\tmoveq.l\t#1,d0")
            out.append("%s:" % lab)
            out.append(mv)
            out.append("\tdbra\td0,%s" % lab)
            i += 4
            continue
    # by-value argument push: lea SRC,a0 / sub #n,sp / move.l sp,a2 /
    # move.l (a0)+,(a2)+ ...  -> a dbf loop walking a1
    if m0 and m0.group(2) == 'a0' and i + 3 < len(lines):
        msub = re.match(r'\tsubq?(?:\.l)?\t#(\d+),sp$', lines[i+1])
        if (msub and lines[i+2] == '\tmove.l\tsp,a2' and
                re.match(r'\tmove\.l\t\(a0\)\+,\(a2\)\+$', lines[i+3])):
            nlong = int(msub.group(1)) // 4
            k = i + 3
            while (k + 1 < len(lines) and
                   re.match(r'\tmove\.l\t\(a0\)\+,\(a2\)\+$', lines[k + 1])):
                k += 1
            if k - (i + 2) == nlong:
                lab = "Ldbf%d" % n
                n += 1
                out.append("\tlea\t%s,a1" % m0.group(1))
                out.append(lines[i+1])
                out.append(lines[i+2])
                out.append("\tmoveq.l\t#%d,d0" % (nlong - 1))
                out.append("%s:" % lab)
                out.append("\tmove.l\t(a1)+,(a2)+")
                out.append("\tdbra\td0,%s" % lab)
                i = k + 1
                continue
    out.append(lines[i])
    i += 1
open(p, "w").write("\n".join(out))
