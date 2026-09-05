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
Tools:  m68k-elf-as / -ld / -objcopy (override via $AS/$LD/$OBJCOPY).  No Ghidra needed.

Symbols and original bytes come from the tree, not from a running Ghidra: the addresses out of
recon/ghidra_export.json and the bytes out of simcity/SIMCITY.PRG with its GEMDOS relocation
chain applied.  This used to query GhidraMCP, which made the result depend on which program the
GUI happened to have open - and when that silently became a different binary, every symbol
resolved to garbage and the whole run failed at the link step.  Refresh the export with
recon/export_ghidra.py when names change in Ghidra.
"""
import glob, json, os, re, struct, subprocess, sys, tempfile

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
AS = os.environ.get("AS", "m68k-elf-as")            # overridable from the Makefile
LD = os.environ.get("LD", "m68k-elf-ld")
OBJCOPY = os.environ.get("OBJCOPY", "m68k-elf-objcopy")
HDR = re.compile(r"[|;]\s*----\s*(\w+)\s*@\s*(0x[0-9a-fA-F]+)\s*\((\d+)\s*bytes\)\s*----")
# symbol -> address (functions + globals), for the .set prelude
def symbol_table():
    d = json.load(open(os.path.join(REPO, "recon", "ghidra_export.json")))
    syms = {}
    for f in d["functions"]:
        syms[f["name"]] = int(f["addr"], 16)
    for g in d.get("globals", []):
        syms.setdefault(g["name"], int(g["addr"], 16))
    # An asm module may call another module's entry point by the name THAT module exports,
    # which is not always the name the export holds: sched.s exports task_yield_l where
    # Ghidra says task_yield (the C side reaches it through a macro that widens the argument).
    # The Atari hardware and lowmem registers are address MACROS in the header, not symbols in
    # any object, so pick them up from there - sound.s reaches psg_select/psg_write/mfp_gpip
    # by name and nothing else defines them.
    # An extern in our header carries its address in the trailing comment, and where we had to
    # rename a symbol to keep 8-char DRI names distinct (cover_glyphs_min for
    # minimap_coverage_glyphs) that is the ONLY place the new name is tied to an address.
    for m in re.finditer(r'^extern\s+[^;]*?\b(\w+)\s*(?:\[[^\]]*\])*\s*;\s*/\* (0x[0-9A-Fa-f]+)',
                         open(os.path.join(REPO, "include", "simcity.h"), errors="replace").read(),
                         re.M):
        syms.setdefault(m.group(1), int(m.group(2), 16))
    for m in re.finditer(r'^#define\s+(\w+)\s+\(\*\([\w ]+\*\)(0x[0-9A-Fa-f]+)L?\)',
                         open(os.path.join(REPO, "include", "simcity.h"), errors="replace").read(),
                         re.M):
        syms.setdefault(m.group(1), int(m.group(2), 16))
    for p in glob.glob(os.path.join(REPO, "src", "asm", "*.s")):
        for line in open(p, errors="replace"):
            m = HDR.match(line)
            if m:
                syms.setdefault(m.group(1), int(m.group(2), 16))
    return syms


# The shipped image with its relocation chain applied - the same bytes Ghidra shows after
# import, computed here so nothing has to be running.
def _relocated_image():
    prg = open(os.path.join(REPO, "simcity", "SIMCITY.PRG"), "rb").read()
    _, ts, ds, bs, ss = struct.unpack(">HIIII", prg[:18])
    img = bytearray(prg[0x1C:0x1C + ts + ds])
    r = 0x1C + ts + ds + ss
    first = struct.unpack(">I", prg[r:r + 4])[0]
    r += 4
    if first:
        off = first
        img[off:off+4] = struct.pack(">I", struct.unpack(">I", img[off:off+4])[0] + BASE)
        while r < len(prg):
            b = prg[r]; r += 1
            if b == 0:
                break
            if b == 1:
                off += 254; continue
            off += b
            img[off:off+4] = struct.pack(">I", struct.unpack(">I", img[off:off+4])[0] + BASE)
    return bytes(img)


BASE = 0x30000
IMG = _relocated_image()

def orig_bytes(addr, n):
    return IMG[addr - BASE:addr - BASE + n]

def preamble(path):
    """file-level lines BEFORE the first routine header - .macro definitions live here and must
    be assembled with the routines that use them, or gas rejects the macro calls."""
    lines = open(path).read().splitlines()
    for i, l in enumerate(lines):
        if HDR.match(l):
            return lines[:i]
    return []

# `| ==== bss @ ASMnn ====` opens a block of storage declarations, not code (see
# gnuas_to_jas.BSSHDR).  It has no address and assembles to no bytes, so it ends the routine
# before it and is not verified.
BSSHDR = re.compile(r"[|;]\s*====\s*bss\s*@\s*\w+\s*====")

def functions(path):
    """yield (name, addr, length, body_lines) for each delimited routine."""
    lines = open(path).read().splitlines()
    marks = [(i, HDR.match(l)) for i, l in enumerate(lines) if HDR.match(l)]
    stop = next((i for i, l in enumerate(lines) if BSSHDR.search(l)), len(lines))
    for k, (i, m) in enumerate(marks):
        end = marks[k + 1][0] if k + 1 < len(marks) else len(lines)
        yield m.group(1), int(m.group(2), 16), int(m.group(3)), lines[i + 1:min(end, stop)]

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
