#!/usr/bin/env python3
"""Byte-exact verification of the hand-written asm modules against the original binary.

For each function delimited in an .s file by a `; ---- name @ 0xADDR (N bytes) ----` header,
this assembles just that routine with m68k-elf-as (GNU as, Motorola mode) and compares the
resulting machine code to the N bytes at ADDR in the Ghidra image.  Every global/function
symbol the routine references is `.set` to its Ghidra address first, so absolute-addressing
operands encode to the exact same bytes; PC-relative branches are position-independent, so a
routine assembled at org 0 matches the original wherever it lives.

Usage:  python3 recon/verify_asm.py src/asm/render.s [more.s ...]
Requires: m68k-elf-as + m68k-elf-objcopy on PATH, GhidraMCP at http://127.0.0.1:8089.
"""
import re, sys, os, subprocess, tempfile, urllib.request, json

B = "http://127.0.0.1:8089"
def get(ep): return urllib.request.urlopen(B + "/" + ep, timeout=60).read().decode()

# symbol -> address (functions + globals), for the .set prelude
def symbol_table():
    syms = {}
    for l in get("list_functions?limit=8000").splitlines():
        m = re.match(r"(\w+) at ([0-9a-fA-F]+)", l.strip())
        if m: syms[m.group(1)] = int(m.group(2), 16)
    for l in get("list_globals?limit=20000").splitlines():
        m = re.search(r"(\w+) @ ([0-9a-fA-F]{5,8})", l)
        if m: syms.setdefault(m.group(1), int(m.group(2), 16))
    return syms

def orig_bytes(addr, n):
    d = json.loads(get("read_memory?address=0x%x&length=%d" % (addr, n)))
    return bytes.fromhex(d["hex"])

HDR = re.compile(r";\s*----\s*(\w+)\s*@\s*(0x[0-9a-fA-F]+)\s*\((\d+)\s*bytes\)\s*----")

def functions(path):
    """yield (name, addr, length, body_lines) for each delimited routine."""
    lines = open(path).read().splitlines()
    marks = [(i, HDR.match(l)) for i, l in enumerate(lines) if HDR.match(l)]
    for k, (i, m) in enumerate(marks):
        end = marks[k + 1][0] if k + 1 < len(marks) else len(lines)
        yield m.group(1), int(m.group(2), 16), int(m.group(3)), lines[i + 1:end]

LABEL = re.compile(r"^(\w+):")

def verify(path, syms):
    ok = bad = 0
    for name, addr, length, body in functions(path):
        # symbols DEFINED in this routine (its own label + local labels) must not be .set
        defined = {m.group(1) for m in (LABEL.match(l) for l in body) if m}
        prelude = "".join("\t.set %s,0x%x\n" % (n, a)
                          for n, a in syms.items() if n not in defined)
        # assemble at the routine's REAL address so PC-relative refs to external targets
        # (a shared helper reached by bsr, a neighbouring entry point) encode identically.
        src = prelude + "\t.text\n\t.org 0x%x\n" % addr + "\n".join(body) + "\n"
        with tempfile.TemporaryDirectory() as td:
            s, o, b = td + "/a.s", td + "/a.o", td + "/a.bin"
            open(s, "w").write(src)
            r = subprocess.run(["m68k-elf-as", "-m68000", "-o", o, s],
                               capture_output=True, text=True)
            if r.returncode:
                msg = [l for l in r.stderr.splitlines() if "Error" in l or "error" in l]
                print("  ASM-ERR %-24s %s" % (name, (msg[0] if msg else r.stderr.strip())[:120])); bad += 1; continue
            subprocess.run(["m68k-elf-objcopy", "-O", "binary", "--only-section=.text", o, b],
                           check=True)
            got = open(b, "rb").read()[addr:addr + length]     # slice out the routine
            want = orig_bytes(addr, length)
            if got == want:
                print("  OK      %-24s @0x%05x  %d bytes" % (name, addr, length)); ok += 1
            else:
                print("  MISMATCH %-23s @0x%05x  recon=%d orig=%d" % (name, addr, len(got), len(want)))
                for j in range(min(len(got), len(want))):
                    if got[j] != want[j]:
                        print("     first diff at +0x%x: recon=%02x orig=%02x" % (j, got[j], want[j])); break
                bad += 1
    return ok, bad

if __name__ == "__main__":
    syms = symbol_table()
    tot_ok = tot_bad = 0
    for p in sys.argv[1:]:
        print("== %s ==" % p)
        ok, bad = verify(p, syms)
        tot_ok += ok; tot_bad += bad
    print("\n%d verified byte-exact, %d failed" % (tot_ok, tot_bad))
    sys.exit(1 if tot_bad else 0)
