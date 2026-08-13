#!/usr/bin/env python3
"""measure_c_match.py - how byte-identical is the compiled C to the original binary?

This settles whether a byte-identical rebuild is within reach.  It parses the Sozobon
(DRI/GEMDOS-format) object files produced by tools/stemu/link.sh, extracts each C
function's compiled text bytes, and compares them to the same function's bytes in the
original image (read live from Ghidra).  Prints the overall byte-match and the spread.

Prereq: run `tools/stemu/link.sh` once (to produce build/link/c/*.O) and have GhidraMCP
at 127.0.0.1:8089.  Usage: python3 recon/measure_c_match.py
"""
import struct, json, os, glob, urllib.request

B = "http://127.0.0.1:8089"
OBJS = "build/link/c"

def rd(addr, n):
    d = json.loads(urllib.request.urlopen(B + "/read_memory?address=0x%x&length=%d" % (addr, n), timeout=30).read())
    return bytes.fromhex(d["hex"])

def load_addrs():
    return {f["name"]: int(f["addr"], 16) for f in json.load(open("recon/ghidra_export.json"))["functions"]}

def defined_text(path):
    """(text bytes, {symbol: text-offset}) for defined text symbols of a DRI .o."""
    b = open(path, "rb").read()
    if len(b) < 28:
        return b"", {}
    magic, ts, ds, bs, ss = struct.unpack(">HIIII", b[:18])
    if magic != 0x601a or 28 + ts + ds > len(b):
        return b"", {}
    text = b[28:28 + ts]
    sym = b[28 + ts + ds:28 + ts + ds + ss]
    funcs = {}
    for i in range(0, len(sym) - 13, 14):
        e = sym[i:i + 14]
        typ, val = struct.unpack(">HI", e[8:14])
        # DRI a_type bits: 0x8000 defined, 0x0800 external-ref, 0x0200 text-relocatable
        if (typ & 0x8000) and (typ & 0x0200) and not (typ & 0x0800) and val < ts:
            funcs.setdefault(e[:8].rstrip(b"\0").decode("latin1"), val)
    return text, funcs

def main():
    addr = load_addrs()
    tot = match = 0
    per = []
    for p in sorted(glob.glob(os.path.join(OBJS, "*.O"))):
        if os.path.basename(p).startswith("DATA"):
            continue                                  # data objects, not code
        text, funcs = defined_text(p)
        items = sorted(funcs.items(), key=lambda kv: kv[1])
        for k, (n, off) in enumerate(items):
            g = n[1:]                                 # strip Sozobon's leading _
            if g not in addr:
                continue
            end = items[k + 1][1] if k + 1 < len(items) else len(text)
            size = end - off
            if not (4 <= size <= 2000):
                continue
            try:
                orig = rd(addr[g], size)
            except Exception:
                continue
            ours = text[off:off + size]
            m = sum(a == b for a, b in zip(ours, orig))
            tot += size; match += m; per.append((g, size, m / size))
    if not tot:
        print("no functions compared (run tools/stemu/link.sh first?)"); return
    per.sort(key=lambda x: -x[2])
    print("compiled C vs original binary:")
    print("  functions compared : %d" % len(per))
    print("  bytes compared     : %d" % tot)
    print("  overall byte-match : %.1f%%" % (100 * match / tot))
    print("  100%% exact         : %d" % sum(r > 0.999 for _, _, r in per))
    print("  >80%%               : %d" % sum(r > 0.8 for _, _, r in per))
    print("  best functions     : %s" % ", ".join("%s %.0f%%" % (n, 100 * r) for n, _, r in per[:6]))
    print("\nInterpretation: a byte-identical rebuild needs this at ~100%%.  A low number means")
    print("the C is a faithful readable reconstruction, not a matching decompilation - making it")
    print("byte-identical means re-deriving every function so Sozobon emits the original bytes.")

if __name__ == "__main__":
    main()
