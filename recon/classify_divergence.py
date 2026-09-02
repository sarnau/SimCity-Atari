#!/usr/bin/env python3
"""classify_divergence.py <build dir> <pf dump> [max score] - where does each
low-scoring function first stop matching, and which of those go together?

Fixing the reconstruction one function at a time stops paying once the big
ones are done: what is left is a long tail of functions that are each a
handful of bytes out.  Most of those bytes are not unique problems, they are
the same few source idioms over and over - a comparison written the other way
round, a redundant tst, an array walked by index instead of by pointer.

So for every function below the threshold this disassembles our bytes and the
original's, masks the fields the measure masks (relocated addresses, branch
targets), walks forward to the first instruction that differs, and prints it.
Then it groups those by opcode pair, so a shape that costs twenty functions
two bytes each shows up as one line instead of twenty.

Read the aggregate first and the per-function list second: the aggregate says
what to go and learn, the list says where to go and try it.
"""
import bisect, json, os, re, struct, subprocess, sys

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(REPO, "recon"))
import mangle_syms

ADDR = {f["name"]: int(f["addr"], 16)
        for f in json.load(open(os.path.join(REPO, "recon",
                                             "ghidra_export.json")))["functions"]}
SORTED = sorted(ADDR.values())
NAME_MAP = json.load(open(os.path.join(REPO, "recon", "name_map.json")))
REV = {v: k for k, v in NAME_MAP.items()}
MANGLE = mangle_syms.build_map()

PRG = open(os.path.join(REPO, "simcity", "SIMCITY.PRG"), "rb").read()
_, TS, DS, _, _ = struct.unpack(">HIIII", PRG[:18])
IMG = PRG[0x1C:0x1C + TS + DS]

# A branch target or an absolute address is not a difference we control, so
# blank those out.  Relocated immediates need more care: in our object file the
# field is still zero, while in the linked original it already holds the final
# address, so "#0" against a large value is a match, not a divergence.
MASK = [(re.compile(r'0x[0-9a-f]+'), 'X')]
IMM = re.compile(r'#(-?\d+)')


def same(a, b):
    """are these the same instruction, once relocated fields are allowed for?"""
    if a == b:
        return True
    if IMM.sub('#I', a) != IMM.sub('#I', b):
        return False
    ia = [int(x) for x in IMM.findall(a)]
    ib = [int(x) for x in IMM.findall(b)]
    for x, y in zip(ia, ib):
        if x != y and not (x == 0 and abs(y) >= 0x10000):
            return False
    return True


def objdump(path):
    out = subprocess.run(['m68k-elf-objdump', '-D', '-b', 'binary', '-m', 'm68k',
                          path], capture_output=True, text=True).stdout
    insts = []
    for line in out.splitlines():
        p = line.split('\t')
        if len(p) >= 3:
            t = p[2].strip()
            for rx, rep in MASK:
                t = rx.sub(rep, t)
            insts.append(t)
    return insts


def object_index(bdir):
    """mangled symbol -> (object file, offset table) for every compiled module"""
    where = {}
    for fn in sorted(os.listdir(bdir)):
        if not fn.endswith('.O'):
            continue
        b = open(os.path.join(bdir, fn), 'rb').read()
        _, t2, d2, _, s2 = struct.unpack(">HIIII", b[:18])
        text = b[28:28 + t2]
        sym = b[28 + t2 + d2:28 + t2 + d2 + s2]
        defs = []
        for i in range(0, len(sym) - 13, 14):
            e = sym[i:i + 14]
            typ, val = struct.unpack(">HI", e[8:14])
            if (typ & 0x8000) and (typ & 0x0200) and not (typ & 0x0800) and val < t2:
                defs.append((val, e[:8].rstrip(b"\0").decode()))
        defs.sort()
        for k, (off, nm) in enumerate(defs):
            end = defs[k + 1][0] if k + 1 < len(defs) else t2
            if nm in where:
                where[nm] = None        # 8-char collision: can't tell them apart
            else:
                where[nm] = text[off:end]
    return where


def main(bdir, pf, limit):
    where = object_index(bdir)
    rows, agg, skipped = [], {}, []
    for line in open(pf):
        p = line.split()
        name, score = p[1], float(p[2])
        if score >= limit or name not in ADDR:
            continue
        a = ADDR[name]
        i = bisect.bisect_right(SORTED, a)
        if i >= len(SORTED):
            continue
        recon = REV.get(name, name)
        tgt = ('_' + MANGLE.get(recon, recon))[:8]
        if where.get(tgt) is None:
            skipped.append(name)
            continue
        open('/tmp/_cd_a.bin', 'wb').write(where[tgt])
        open('/tmp/_cd_b.bin', 'wb').write(IMG[a - 0x30000:SORTED[i] - 0x30000])
        A, B = objdump('/tmp/_cd_a.bin'), objdump('/tmp/_cd_b.bin')
        k = 0
        while k < min(len(A), len(B)) and same(A[k], B[k]):
            k += 1
        ours = A[k] if k < len(A) else '<end>'
        orig = B[k] if k < len(B) else '<end>'
        key = (ours.split()[0] if ours != '<end>' else '<end>',
               orig.split()[0] if orig != '<end>' else '<end>')
        agg.setdefault(key, []).append(name)
        rows.append((k, name, score, len(where[tgt]), SORTED[i] - a, ours, orig))

    rows.sort(key=lambda r: -r[0])
    print("%-26s %5s %5s/%-5s %4s  %-24s | %s"
          % ("function", "score", "ours", "orig", "at", "ours", "original"))
    for k, name, score, so, oo, ours, orig in rows:
        print("%-26s %5.1f %5d/%-5d %4d  %-24s | %s"
              % (name, score, so, oo, k, ours[:24], orig[:40]))

    if skipped:
        print("\n%d functions skipped (8-char symbol collision): %s"
              % (len(skipped), " ".join(sorted(skipped))))
    print("\n%-22s %5s  functions" % ("first divergence", "count"))
    for key, names in sorted(agg.items(), key=lambda kv: -len(kv[1])):
        print("%-22s %5d  %s" % ("%s -> %s" % key, len(names),
                                 " ".join(sorted(names)[:6])
                                 + (" ..." if len(names) > 6 else "")))


if __name__ == "__main__":
    main(sys.argv[1], sys.argv[2],
         float(sys.argv[3]) if len(sys.argv) > 3 else 90.0)
