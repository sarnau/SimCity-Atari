#!/usr/bin/env python3
"""Byte-exact verification of the hand-written asm modules against the original binary.

For each routine delimited in an .s file by a `| ---- name @ 0xADDR (N bytes) ----` header,
this assembles the whole module in one unit with m68k-elf-as (GNU as, Motorola mode) - every
routine placed at its real load address via `.org`, and each referenced global/function symbol
`.set` to its Ghidra address - then links (m68k-elf-ld, .text at VMA 0) so absolute references
to in-section labels resolve, and compares each routine's machine code byte-for-byte to the
bytes at ADDR in the Ghidra image.  Real addresses make both the absolute-addressing operands
and the cross-routine short branches encode exactly as in the shipped binary.

Usage:  python3 recon/verify_asm.py src/asm/render.s [more.s ...]   (or `make verify-asm`)
Tools:  m68k-elf-as / -ld / -objcopy (override via $AS/$LD/$OBJCOPY); GhidraMCP at :8089.
"""
import glob, re, sys, os, subprocess, tempfile, urllib.request, json

AS = os.environ.get("AS", "m68k-elf-as")            # overridable from the Makefile
LD = os.environ.get("LD", "m68k-elf-ld")
OBJCOPY = os.environ.get("OBJCOPY", "m68k-elf-objcopy")
B = "http://127.0.0.1:8089"
HDR = re.compile(r"[|;]\s*----\s*(\w+)\s*@\s*(0x[0-9a-fA-F]+)\s*\((\d+)\s*bytes\)\s*----")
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
    # An asm module may call another module's entry point by the name THAT module exports,
    # which is not always the name Ghidra holds: sched.s exports task_yield_l where Ghidra
    # says task_yield (the C side reaches it through a macro that widens the argument).
    # Register every routine header in the tree so cross-module asm calls resolve.
    for p in glob.glob(os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))),
                                    "src", "asm", "*.s")):
        for line in open(p, errors="replace"):
            m = HDR.match(line)
            if m: syms.setdefault(m.group(1), int(m.group(2), 16))
    return syms

def orig_bytes(addr, n):
    d = json.loads(get("read_memory?address=0x%x&length=%d" % (addr, n)))
    return bytes.fromhex(d["hex"])

def preamble(path):
    """file-level lines BEFORE the first routine header - .macro definitions live here and must
    be assembled with the routines that use them, or gas rejects the macro calls."""
    lines = open(path).read().splitlines()
    for i, l in enumerate(lines):
        if HDR.match(l):
            return lines[:i]
    return []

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
    funcs = list(functions(path))
    if not funcs:
        return 0, 0
    # every label defined anywhere in the file (routine names, inner entries, local labels)
    # is a real in-file symbol, so it must NOT also be pinned by the .set prelude
    defined = set()
    for name, addr, length, body in funcs:
        defined.add(name)
        defined |= {m.group(1) for m in (LABEL.match(l) for l in body) if m}
    prelude = "".join("\t.set %s,0x%x\n" % (n, a) for n, a in syms.items() if n not in defined)
    # assemble ALL routines in one unit, each at its real .org (sorted, so .org never rewinds).
    # inter-routine bsr/jmp then resolve to real labels and encode PC-relative exactly.
    src = [prelude, "\t.text"] + preamble(path)
    for name, addr, length, body in sorted(funcs, key=lambda f: f[1]):
        src.append("\t.org 0x%x" % addr)
        src.extend(body)
    with tempfile.TemporaryDirectory() as td:
        s, o, e, b = td + "/a.s", td + "/a.o", td + "/a.elf", td + "/a.bin"
        open(s, "w").write("\n".join(src) + "\n")
        r = subprocess.run([AS, "-m68000", "-o", o, s], capture_output=True, text=True)
        if r.returncode:
            for l in r.stderr.splitlines():                 # print every non-empty diagnostic
                if l.strip(): print("  ASM-ERR", l.strip()[:140])
            return 0, len(funcs)
        # link with .text at VMA 0 so absolute references to in-section labels (jump tables,
        # #label immediates) resolve to their real addresses instead of staying 0 relocations
        r = subprocess.run([LD, "-Ttext=0", "-e", "0", "-o", e, o],
                           capture_output=True, text=True)
        if r.returncode:
            for l in r.stderr.splitlines():                 # print every non-empty diagnostic
                if l.strip(): print("  LD-ERR", l.strip()[:140])
            return 0, len(funcs)
        subprocess.run([OBJCOPY, "-O", "binary", "--only-section=.text", e, b], check=True)
        image = open(b, "rb").read()
    for name, addr, length, body in funcs:
        got = image[addr:addr + length]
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
