#!/usr/bin/env python3
"""fix_dbf_copies.py <file.SO> - rewrite hcc 1.40's unrolled 8-byte struct
copies into v121's dbf loop form (source walks a0, dest a1).  Idempotent."""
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
            out.append("\tlea\t%s,a0" % m1.group(1))
            out.append("\tlea\t%s,a1" % m0.group(1))
            out.append("\tmoveq.l\t#1,d0")
            out.append("%s:" % lab)
            out.append("\tmove.l\t(a0)+,(a1)+")
            out.append("\tdbra\td0,%s" % lab)
            i += 4
            continue
    out.append(lines[i])
    i += 1
open(p, "w").write("\n".join(out))
