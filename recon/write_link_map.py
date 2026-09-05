#!/usr/bin/env python3
"""Copy Sozobon LD's load map out of a link log into recon/link_map.txt.

    python3 recon/write_link_map.py <conout.txt> <LDFILE> [dest]

LD's `-m` map IS the object layout - one line per object, in link order, with the address and
size of each section it contributes - and docs/ARCHITECTURE.md's object table is generated from
it.  Two reasons this is copied into the repo rather than read from build/:

  * the document then regenerates identically on a clean checkout with no build present, so
    `make docs` after a fresh clone produces no diff;
  * LD truncates a name to eight characters in the map, which loses the `.LO`/`.JO`/`.LB`
    suffix that says whether an object is a merged unit, assembled hand-asm or an extracted
    archive member.  LDFILE has the full names, so they are substituted back here.

A failed link writes no map; in that case the last good one is left alone.
"""
import os, re, sys

HEADER = (
    "# Sozobon LD's load map for the byte-identical link - one line per object, in link\n"
    "# order: NAME<TAB>T <size> @<addr> [D ...] [B ...], addresses at load base 0.\n"
    "# Written by tools/stemu/link.sh (recon/write_link_map.py), with the full object names\n"
    "# LD's own map truncates to eight characters.  docs/ARCHITECTURE.md's object table is\n"
    "# generated from THIS file, so the document regenerates identically with no build present.\n")

ROW = re.compile(r'^([A-Z0-9_.]+)\t((?:[TDB] [0-9a-f]+ @[0-9a-f]+\t?)+)\s*$', re.M)

def main():
    log, ldfile = sys.argv[1], sys.argv[2]
    dst = sys.argv[3] if len(sys.argv) > 3 else os.path.join(
        os.path.dirname(os.path.abspath(__file__)), "link_map.txt")
    if not (os.path.exists(log) and os.path.exists(ldfile)):
        return 0
    full = {}
    for line in open(ldfile, errors="replace").read().split():
        full.setdefault(os.path.splitext(line.strip())[0][:8], line.strip())
    text = open(log, errors="replace").read().replace("\r", "")
    rows = ["%s\t%s" % (full.get(m.group(1).rstrip("."), m.group(1)), m.group(2).strip())
            for m in ROW.finditer(text)]
    if not rows:
        return 0
    open(dst, "w").write(HEADER + "\n".join(rows) + "\n")
    sys.stderr.write("  link map: %d objects -> %s\n" % (len(rows), os.path.basename(dst)))
    return 0

if __name__ == "__main__":
    sys.exit(main())
