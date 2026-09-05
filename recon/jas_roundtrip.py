#!/usr/bin/env python3
"""jas_roundtrip.py - assemble every instruction form the hand-asm uses with BOTH assemblers
and compare the machine code.

JAS (the Sozobon assembler the runnable link goes through) mis-assembles some instructions
with no diagnostic at all, and twice the only symptom was a size difference in the linked
image: `btst/bset #n,dR` took a long immediate instead of a word, and `movep` dropped its
displacement word entirely while swapping the two register fields in one direction.  Both
corrupted everything downstream of them, because a wrong instruction length makes the next
instruction decode as something else.

So do not wait for the next one to show up as a symptom.  This takes every distinct
instruction in src/asm/*.s, runs it through gnuas_to_jas exactly as the link does, assembles
the original with m68k-elf-as (the reference - verify_asm.py proves that side reproduces the
shipped binary byte for byte) and the translation with JAS, and compares the bytes.

Both sides assemble to an OBJECT, never a linked image, so an undefined symbol is a
relocation with a zero field on both sides and compares equal.  Branches and symbol-operand
jsr/jmp are excluded: JAS legitimately picks a short branch where our layout allows one, and
assembles an intra-unit `jsr sym` as a PC-relative bsr - different bytes, same behaviour
(and `jsr sym.l` is a trap, see gnuas_to_jas).

What this does NOT cover: each instruction is assembled in isolation, so a fault that depends
on what precedes it would not show up here.  It is a check on the ENCODINGS, which is where
both known bugs were.

    python3 recon/jas_roundtrip.py [-v]

Needs m68k-elf-as/nm/objcopy on PATH and a JAS drive - by default the one `make link` builds.
"""
import glob, os, re, struct, subprocess, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, ".."))
sys.path.insert(0, HERE)
import gnuas_to_jas as G
import extract_lib as E

AS = os.environ.get("AS", "m68k-elf-as")
NM = os.environ.get("NM", "m68k-elf-nm")
OBJCOPY = os.environ.get("OBJCOPY", "m68k-elf-objcopy")
DRIVE = os.environ.get("JASDRIVE", os.path.join(ROOT, "build", "link", "c"))
STEMU = os.path.join(ROOT, "tools", "stemu", "stemu")
WORK = os.path.join(ROOT, "build", "jasrt")

# JAS is allowed to differ here - see the module docstring.
SKIP = re.compile(r'^\s*(%s|jsr|jmp|dbf|dbra|db%s)\b' % (G.BR, G.BR[1:]))


def instructions():
    """[(gnu, jas, where)], and the count of forms deliberately not compared."""
    seen, out, skipped = set(), [], set()
    for p in sorted(glob.glob(os.path.join(ROOT, "src", "asm", "*.s"))):
        prefix = "M%s_" % re.sub(r'\W', '', os.path.basename(p).split('.')[0])[:3]
        raw = [x.rstrip('\n') for x in open(p)]
        # .rept and the immediate-EA macros change the line count, so a position in the
        # expanded list is not a line number - find the text back in the file instead.
        srcline = {}
        for n, x in enumerate(raw, 1):
            srcline.setdefault(x.partition('|')[0].strip(), n)
        lines = G.expand_rept(G.expand_ea_macros(raw))
        for _, l in enumerate(lines, 1):
            n = srcline.get(l.partition('|')[0].strip())
            if l.lstrip().startswith('|'):
                continue
            jas = G.translate_line(l, prefix)
            if jas is None:
                continue
            gnu = l.partition('|')[0].rstrip()
            # a label may share the line with the instruction; both sides keep only the code
            gnu = re.sub(r'^\s*\w+:\s*', '\t', gnu)
            jas = re.sub(r'^\s*\w+:\s*', '\t', jas)
            if not gnu.strip() or gnu.lstrip().startswith('.') and not gnu.lstrip().startswith('.word'):
                continue                       # directive, not an instruction
            key = (gnu.strip(), jas.strip())
            if SKIP.match(gnu.lstrip()) or SKIP.match(jas.lstrip()):
                skipped.add(key)
                continue
            if key in seen:
                continue
            seen.add(key)
            out.append((gnu, jas, "%s:%s" % (os.path.basename(p),
                                              n if n else "expanded")))
    return out, len(skipped)


def gas_bytes(items, keys=None):
    """{index: bytes} - assemble the GNU side, one label per instruction.

    `keys` is the list of item indices to assemble (all of them on the first call); a line
    m68k-elf-as rejects is dropped and the rest re-assembled, so one bad form cannot cost the
    whole run.  Keys are the caller's indices throughout, never positions in a filtered list.
    """
    if keys is None:
        keys = list(range(len(items)))
    src = ["\t.text"]
    for i in keys:
        src += ["\t.globl I%04d" % i, "I%04d:" % i, items[i][0]]
    d = tempfile.mkdtemp()
    s, o, b = (os.path.join(d, x) for x in ("t.s", "t.o", "t.bin"))
    open(s, "w").write("\n".join(src) + "\n")
    r = subprocess.run([AS, "-m68000", "-o", o, s], capture_output=True, text=True)
    if r.returncode:
        bad = set()
        for m in re.finditer(r't\.s:(\d+):', r.stderr):
            pos = (int(m.group(1)) - 2) // 3   # 3 lines per item after the .text header
            if 0 <= pos < len(keys):
                bad.add(keys[pos])
        if not bad:
            sys.exit("m68k-elf-as failed:\n" + r.stderr)
        for i in sorted(bad):
            print("  m68k-elf-as rejects, excluded: %-24s %s" % (items[i][2], items[i][0].strip()))
        return gas_bytes(items, [k for k in keys if k not in bad])
    subprocess.run([OBJCOPY, "-O", "binary", "--only-section=.text", o, b], check=True)
    text = open(b, "rb").read()
    syms = {}
    for l in subprocess.run([NM, o], capture_output=True, text=True).stdout.splitlines():
        m = re.match(r'([0-9a-f]+)\s+\S+\s+I(\d{4})$', l.strip())
        if m:
            syms[int(m.group(2))] = int(m.group(1), 16)
    off = sorted(syms.items(), key=lambda kv: kv[1])
    out = {}
    for k, (i, a) in enumerate(off):
        end = off[k + 1][1] if k + 1 < len(off) else len(text)
        out[i] = text[a:end]
    return out


def jas_bytes(items):
    """{index: bytes} - the same instructions through JAS, under stemu."""
    os.makedirs(WORK, exist_ok=True)
    drive = os.path.join(WORK, "c")
    if not os.path.exists(os.path.join(drive, "SOZOBON", "BIN", "JAS.TTP")):
        subprocess.run(["rm", "-rf", drive], check=True)
        os.makedirs(drive)
        subprocess.run(["cp", "-R", os.path.join(DRIVE, "SOZOBON"),
                        os.path.join(drive, "SOZOBON")], check=True)
        subprocess.run(["cp", os.path.join(DRIVE, "MAKE.TTP"), drive], check=True)
        open(os.path.join(drive, "MAKEFILE"), "w").write(
            "B = C:\\SOZOBON\\BIN\n\nt :\n\t-$B\\JAS.TTP -o T.O T.S\n\t$B\\ECHO.TTP JDONE\n")
    src = ["\t.text"]
    for i, (_, jas, _) in enumerate(items):
        src += ["\t.globl I%04d" % i, "I%04d:" % i, jas]
    open(os.path.join(drive, "T.S"), "w", newline="").write("\r\n".join(src) + "\r\n")
    obj = os.path.join(drive, "T.O")
    if os.path.exists(obj):
        os.unlink(obj)
    subprocess.run([STEMU, "-d", drive, r"C:\MAKE.TTP"], capture_output=True)
    if not os.path.exists(obj):
        return None
    body = open(obj, "rb").read()
    if len(body) < 28 or body[:2] != b"\x60\x1a":
        return None                            # JAS died; the object is empty or truncated
    _, ts, ds, bs, ss = struct.unpack(">HIIII", body[:18])
    text = body[28:28 + ts]
    # DRI keeps a relocation word per TEXT word; GNU/ELF puts an addend in the relocation and
    # leaves the field zero, DRI writes the addend into the field itself.  Same instruction,
    # different ABI - so blank the fields the linker fills on both sides before comparing.
    rel = body[28 + ts + ds + ss:28 + ts + ds + ss + ts]
    mask = bytearray(ts)
    i = 0
    while i < len(rel) // 2:
        kind = struct.unpack(">H", rel[2 * i:2 * i + 2])[0] & 7
        if kind == 5:
            mask[2 * i:2 * i + 4] = b"\x01" * 4
            i += 2
            continue
        if kind in (1, 2, 3, 4, 6):
            mask[2 * i:2 * i + 2] = b"\x01\x01"
        i += 1
    syms = {}
    for name, o in E.symbols(body):
        m = re.match(r'_?I(\d{4})$', name)
        if m:
            syms[int(m.group(1))] = o
    off = sorted(syms.items(), key=lambda kv: kv[1])
    out = {}
    for k, (i, a) in enumerate(off):
        end = off[k + 1][1] if k + 1 < len(off) else ts
        out[i] = (text[a:end], bytes(mask[a:end]))
    return out


def jas_bisect(items):
    """JAS dies without a diagnostic on some inputs; find the line that kills it."""
    if len(items) == 1:
        return items[0]
    half = len(items) // 2
    for part in (items[:half], items[half:]):
        if jas_bytes(part) is None:
            return jas_bisect(part)
    return None


def main():
    verbose = "-v" in sys.argv
    items, skipped = instructions()
    print("%d distinct instruction forms in src/asm/*.s (%d branch/call forms not compared -"
          " JAS is allowed to size those differently)" % (len(items), skipped))
    gas = gas_bytes(items)
    jas = jas_bytes(items)
    if jas is None:
        bad = jas_bisect(items)
        sys.exit("JAS died with no diagnostic on: %s\n  %s" % (bad[2], bad[1].strip()))
    bad = []
    for i, (gnu, j, where) in enumerate(items):
        a, bm = gas.get(i), jas.get(i)
        if a is None or bm is None:
            continue
        b, mask = bm
        if len(a) != len(b) or any(not mask[k] and a[k] != b[k] for k in range(len(a))):
            bad.append((where, gnu.strip(), j.strip(), a, b))
    for where, gnu, j, a, b in bad:
        print("\nMISMATCH %s" % where)
        print("  gnu  %-34s %s" % (gnu, a.hex(' ')))
        print("  jas  %-34s %s" % (j, b.hex(' ')))
    if verbose and not bad:
        for i, (gnu, j, where) in enumerate(items):
            print("  ok  %-34s %s" % (gnu.strip(), gas.get(i, b"").hex(' ')))
    print("\n%d of %d compared, %d assemble differently"
          % (len(gas), len(items), len(bad)))
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
