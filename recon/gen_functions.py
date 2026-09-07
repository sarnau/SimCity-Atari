#!/usr/bin/env python3
"""gen_functions.py - generate docs/FUNCTIONS.md, a browsable index of every named
function in the SIMCITY Ghidra database.

Reads recon/ghidra_export.json (produced by recon/export_ghidra.py) and emits one
markdown table per address band (the same bands recon/gen_source.py buckets the
decompiled bodies into), each row: load address, recovered prototype, and a one-line
summary taken from the function's Ghidra plate comment.

Refresh recipe:  python3 recon/export_ghidra.py && python3 recon/gen_functions.py
"""
import os, re, json, glob

HERE = os.path.dirname(__file__)
SPANS = []
ROOT = os.path.normpath(os.path.join(HERE, ".."))
EXPORT = os.path.join(HERE, "ghidra_export.json")
OUT = os.path.join(HERE, "..", "docs", "FUNCTIONS.md")

# Same address bands as recon/gen_source.py; (lo, hi, short label, description).
BANDS = [
    (0x30000, 0x31c40, "Runtime", "crt0 / dLibs / traps / string-mem / long-math"),
    (0x31c40, 0x3a000, "Simulation core", "init, map scan, zones, disasters, eval, budget"),
    (0x3a000, 0x43122, "UI & rendering", "windows, dialogs, menus, sprites, blitters, sound"),
    (0x43122, 0x44000, "GEM + FFP library", "GEMFAST AES/VDI bindings + Sozobon FFP float"),
]

# ---- the reconstruction side: which file implements each address, and what it says ------
# Ghidra's name and the reconstruction's are not always the same word.  Sozobon truncates a
# symbol to eight characters including the underscore and merges two that collide, so ~70
# functions had to be renamed to stay distinct - `messa_once_sen` is Ghidra's `set_message_once`.
# include/simcity.h declares every reconstructed function WITH ITS ADDRESS, which is the only
# thing that survives a rename, so the join is by address and never by name.
DECL = re.compile(r'^[A-Za-z_][\w \t\*]*?\b(\w+)\s*\(\s*\)\s*;\s*/\*\s*(0x[0-9a-fA-F]+)')
KRDEF = re.compile(r'^[A-Za-z_][\w \t\*]*?\b(\w+)\s*\(')
ASMHDR = re.compile(r'----\s*(\w+)\s*@\s*(0x[0-9a-fA-F]+)')

def recon_index():
    """addr -> (source name, module, doc comment) for everything the tree implements."""
    name_at = {}
    for l in open(os.path.join(ROOT, "include", "simcity.h"), errors="replace"):
        m = DECL.match(l)
        if m:
            name_at[int(m.group(2), 16)] = m.group(1)
    where, doc = {}, {}
    for path in sorted(glob.glob(os.path.join(ROOT, "src", "*.c"))):
        base = os.path.basename(path)
        lines = open(path, errors="replace").read().split("\n")
        for i, l in enumerate(lines):
            m = KRDEF.match(l)
            if not m or l.rstrip().endswith(";"):
                continue
            where.setdefault(m.group(1), base)
            doc.setdefault(m.group(1), _comment_above(lines, i))
    for path in sorted(glob.glob(os.path.join(ROOT, "src", "asm", "*.s"))):
        base = "asm/" + os.path.basename(path)
        for m in ASMHDR.finditer(open(path, errors="replace").read()):
            name_at.setdefault(int(m.group(2), 16), m.group(1))
            where.setdefault(m.group(1), base)
    out = {}
    for a, n in name_at.items():
        out[a] = (n, where.get(n), doc.get(n, ""))
    return out

LINK_MAP = os.path.join(ROOT, "recon", "link_map.txt")


def link_spans():
    """[(start, end, object)] over TEXT, from LD's own load map (addresses at load base 0,
    so +0x30000 to reach the Ghidra addresses).  Used to say where a function the tree does
    not implement actually comes from - an archive member has a `.LB` object of its own."""
    spans = []
    if not os.path.exists(LINK_MAP):
        return spans
    for line in open(LINK_MAP):
        if line.startswith("#") or "\t" not in line:
            continue
        name, rest = line.split("\t", 1)
        m = re.search(r"T ([0-9a-f]+) @([0-9a-f]+)", rest)
        if m:
            size, addr = int(m.group(1), 16), int(m.group(2), 16)
            spans.append((addr + 0x30000, addr + 0x30000 + size, name.strip()))
    spans.sort()
    return spans


def owner(spans, addr):
    for lo, hi, name in spans:
        if lo <= addr < hi:
            return name
    return None


def _comment_above(lines, i):
    """the /* ... */ block immediately above line i, flattened - the function's own doc."""
    blk, j = [], i - 1
    while j >= 0 and not lines[j].strip():        # a blank line between the comment and the
        j -= 1                                    # definition is common and means nothing
    while j >= 0:
        t = lines[j].strip()
        if not (t.startswith(("*", "/*")) or t.endswith("*/")):
            break
        blk.insert(0, t)
        if t.startswith("/*"):
            break
        j -= 1
    if not blk or not blk[0].startswith("/*"):
        return ""
    t = " ".join(x.lstrip("/").lstrip("*").strip() for x in blk)
    t = re.sub(r'\s*\*/\s*$', '', re.sub(r'\s+', ' ', t)).strip()
    # a section banner ("---- the driver ----") documents the run of functions after it, not the
    # first one, and reads as nonsense in a per-function summary.  Drop the rule and keep what it
    # says only if that leaves a real sentence.
    t = re.sub(r'^[-=* ]{4,}', '', t)
    t = re.sub(r'[-=* ]{4,}$', '', t).strip()
    return "" if len(t) < 12 else t

def anchor(title):                                   # GitHub heading-anchor algorithm
    a = re.sub(r'[^\w\s-]', '', title.lower())
    return a.replace(' ', '-')

def summary(plate):
    """One-line gist from a Ghidra plate comment (first sentence, whitespace-collapsed)."""
    if not plate:
        return ""
    t = re.sub(r'\*+/\s*$', '', re.sub(r'^\s*/\*+', '', plate.strip()))
    t = re.sub(r'\s+', ' ', t).strip()
    if t.startswith("WARNING:"):                     # Ghidra decompiler notes, not descriptions
        return ""
    m = re.match(r'(.{0,150}?[.!?])(?:\s|$)', t)     # up to the first sentence end
    s = (m.group(1) if m else t[:150]).strip()
    return s.replace('|', r'\|')                     # keep markdown table cells intact

def row_fields(f):
    """(prototype cell, summary cell) — recovering the real decl when a plate comment
    leaked into the exported signature, and using that leaked text as the summary."""
    sig = (f.get("sig") or "").strip()
    leaked = ""
    if "*/" in sig:                                  # a plate comment leaked into the decl
        leaked, _, sig = sig.rpartition("*/")
        sig = sig.strip()
    if not sig:
        sig = "%s()" % f["name"]
    summ = summary(f.get("plate", "")) or (summary("/*" + leaked) if leaked else "")
    return "`%s`" % sig.replace('|', r'\|'), summ

def main():
    global SPANS
    SPANS = link_spans()
    global RECON
    RECON = recon_index()
    data = json.load(open(EXPORT))
    funcs = sorted(data["functions"], key=lambda f: int(f["addr"], 16))
    total = len(funcs)

    # counts the header quotes, measured rather than estimated
    RENAMED = UNMAPPED = WITH_SUMMARY = 0
    for f in funcs:
        rn, mod, rdoc = RECON.get(int(f["addr"], 16), (None, None, ""))
        if mod and rn and rn != f["name"]:
            RENAMED += 1
        if not mod:
            obj = owner(SPANS, int(f["addr"], 16))
            if not (obj and obj.endswith(".LB")):
                UNMAPPED += 1
        _, summ = row_fields(f)
        if summ or rdoc:
            WITH_SUMMARY += 1

    out = []
    out.append("# Function index")
    out.append("")
    out.append("Every named function in the SIMCITY Ghidra database (%d total), sorted by load "
               "address and grouped by subsystem band. Auto-generated by `recon/gen_functions.py` "
               "from `recon/ghidra_export.json` — regenerate with "
               "`python3 recon/export_ghidra.py && python3 recon/gen_functions.py`." % total)
    out.append("")
    out.append("**Module** is the file in the reconstruction that implements the address, joined "
               "**by address** rather than by name: %d functions carry a name in the source that the "
               "Ghidra export does not have — the renames that keep symbols distinct once Sozobon "
               "truncates them to eight characters including the underscore — so where the two "
               "disagree the source's name is shown after the file "
               "(`evaluation.c · messa_once_sen`). *An italic name* is not ours at all: it is the "
               "archive member LD's own load map says supplies that address (`recon/link_map.txt`). "
               "A remaining `—` is an address the tree does implement but the name join missed; there "
               "are %d, and they are left visible rather than papered over. **Summary** is the Ghidra "
               "plate comment, or the function's own comment in the source where Ghidra has none — %d "
               "of the %d have one, so a blank cell means nobody has written the sentence yet. "
               "A `—` in **Module** no longer means \"library\" — the archives are named "
               "explicitly now." % (RENAMED, UNMAPPED, WITH_SUMMARY, total))
    out.append("")
    # table of contents with per-band counts
    counts = [sum(1 for f in funcs if lo <= int(f["addr"], 16) < hi) for lo, hi, _, _ in BANDS]
    other = total - sum(counts)
    out.append("| Band | Range | Functions |")
    out.append("|------|-------|-----------|")
    for (lo, hi, short, _), n in zip(BANDS, counts):
        out.append("| [%s](#%s) | `0x%05x–0x%05x` | %d |" % (short, anchor(short), lo, hi, n))
    if other:
        out.append("| [Other](#other) | — | %d |" % other)
    out.append("")

    def emit_band(short, desc, rows):
        out.append("## " + short)
        if desc:
            out.append("")
            out.append("_%s_" % desc)
        out.append("")
        out.append("| Address | Prototype | Module | Summary |")
        out.append("|---------|-----------|--------|---------|")
        for f in rows:
            p, summ = row_fields(f)
            rn, mod, rdoc = RECON.get(int(f["addr"], 16), (None, None, ""))
            if not summ and rdoc:                    # Ghidra has no plate: use the source's own
                summ = summary("/* " + rdoc)
            cell = "—"
            if mod:
                cell = "`%s`" % mod
                if rn and rn != f["name"]:           # renamed to survive 8-char truncation
                    cell += " · `%s`" % rn
            else:
                # No module of ours claims this address.  If LD's map says an extracted archive
                # member (`.LB`) owns it, that is the answer - the tree genuinely does not
                # implement it.  If one of OUR objects owns it, the tree does implement it and the
                # name map simply missed it; leave the `—` visible rather than paper over the gap.
                obj = owner(SPANS, int(f["addr"], 16))
                if obj and obj.endswith(".LB"):
                    cell = "*%s*" % obj[:-3].lower()
            out.append("| `%s` | %s | %s | %s |" % (f["addr"], p, cell, summ))
        out.append("")

    seen = set()
    for lo, hi, short, desc in BANDS:
        rows = [f for f in funcs if lo <= int(f["addr"], 16) < hi]
        seen.update(id(f) for f in rows)
        emit_band(short, desc, rows)
    leftover = [f for f in funcs if id(f) not in seen]
    if leftover:
        emit_band("Other", "functions outside the four main bands", leftover)

    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    open(OUT, "w").write("\n".join(out) + "\n")
    have_mod = sum(1 for f in funcs if RECON.get(int(f["addr"], 16), (0, None, 0))[1])
    print("wrote %s  (%d functions, %d bands, %d mapped to a module)"
          % (os.path.normpath(OUT), total, len(BANDS), have_mod))

if __name__ == "__main__":
    main()
