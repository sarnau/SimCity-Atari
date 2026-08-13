#!/usr/bin/env python3
"""Phase-1 source generator: turn recon/ghidra_export.json into a first-pass
include/ (types, enums, globals, prototypes) + src/ (decompiled bodies) tree.

NOTE: src/ holds Ghidra pseudo-C (undefined4/CONCAT22/etc.) - a starting point
for the reconstruction, NOT yet compilable. The headers are clean-ish."""
import json, os, re
HERE = os.path.dirname(__file__)
ROOT = os.path.dirname(HERE)
D = json.load(open(os.path.join(HERE, "ghidra_export.json")))
INC = os.path.join(ROOT, "include"); SRC = os.path.join(ROOT, "src")
os.makedirs(INC, exist_ok=True); os.makedirs(SRC, exist_ok=True)

def decl(ctype, name):
    """Format 'TYPE[N]' / 'TYPE *[N]' / 'TYPE' + name as a C declaration."""
    ctype = ctype.strip()
    m = re.match(r"(.*?)((?:\s*\[\d+\])+)$", ctype)
    arr = ""
    if m:
        ctype, arr = m.group(1).strip(), m.group(2).replace(" ", "")
    return "%s %s%s" % (ctype, name, arr)

# ---- prelude: Ghidra pseudo-types so the headers are self-consistent ----
prelude = """/* ghidra_prelude.h - Ghidra pseudo-C base types (auto-generated) */
#ifndef GHIDRA_PRELUDE_H
#define GHIDRA_PRELUDE_H
typedef unsigned char  byte, undefined1, undefined;
typedef unsigned short ushort, undefined2, word;
typedef unsigned int   uint;
typedef unsigned long  ulong, undefined4, dword;
typedef unsigned long long undefined8, ulonglong;
/* BOOL is emitted as `typedef enum { NO, YES } BOOL;` in simcity_types.h. */
typedef void (*code)();
#ifndef NULL
#define NULL 0
#endif
/* NB: Sozobon `int` is 16 bits; treat `int`/`short` accordingly. */
#endif
"""
open(os.path.join(INC, "ghidra_prelude.h"), "w").write(prelude)

# ---- types (enums + structs, structs in dependency order) ----
struct_names = {s["name"] for s in D["structs"]}
def deps(s):
    out = set()
    for f in s["fields"]:
        for sn in struct_names:
            if re.search(r"\b%s\b" % re.escape(sn), f["type"]) and sn != s["name"]:
                out.add(sn)
    return out
ordered, seen = [], set()
def emit(s):
    if s["name"] in seen: return
    for dn in deps(s):
        ds = next((x for x in D["structs"] if x["name"] == dn), None)
        if ds: emit(ds)
    seen.add(s["name"]); ordered.append(s)
for s in D["structs"]: emit(s)

th = ["/* simcity_types.h - enums + structs (auto-generated from Ghidra) */",
      "#ifndef SIMCITY_TYPES_H", "#define SIMCITY_TYPES_H",
      '#include "ghidra_prelude.h"', ""]
for e in sorted(D["enums"], key=lambda x: x["name"]):
    # `bool` duplicates BOOL's NO/YES enumerators - emit it as a plain typedef instead.
    if e["name"] == "bool":
        th.append("typedef byte bool;   /* %dB - NO/YES come from the BOOL enum */" % e["size"])
        continue
    mem = ", ".join("%s = %d" % (k, v) for k, v in sorted(e["members"].items(), key=lambda x: x[1]))
    th.append("typedef enum { %s } %s;   /* %dB */" % (mem, e["name"], e["size"]))
th.append("")
for s in ordered:
    th.append("typedef struct %s {" % s["name"])
    for f in s["fields"]:
        th.append("    %s;   /* +0x%02x */" % (decl(f["type"], f["name"]), f["off"]))
    th.append("} %s;   /* %dB */\n" % (s["name"], s["size"]))
th.append("#endif")
open(os.path.join(INC, "simcity_types.h"), "w").write("\n".join(th))

# ---- globals + prototypes ----
gh = ["/* simcity.h - globals + function prototypes (auto-generated from Ghidra) */",
      "#ifndef SIMCITY_H", "#define SIMCITY_H", '#include "simcity_types.h"', "",
      "/* ---- %d globals ---- */" % len(D["globals"])]
for g in sorted(D["globals"], key=lambda x: x["addr"]):
    t = g["type"]
    if t in ("undefined", "") or t.startswith("undefined "): t = "byte"
    a = int(g["addr"], 16)
    # Atari lowmem system cells (addr < TEXT base 0x30000) and ST hardware registers
    # (IO, addr >= 0xFF0000) must be reached by ABSOLUTE address, as the original did.
    # Emit them as macros - a direct absolute load/store, no symbol - not extern vars:
    # there is nothing to link against, and Sozobon LD truncates the output if an object
    # exports absolute equ symbols.  (Scalars/pointers only; an array/struct there would
    # need a different form, but the reconstruction has none.)
    if (a < 0x30000 or a >= 0xFF0000) and "[" not in decl(t, g["name"]):
        gh.append("#define %s (*(%s *)0x%xL)   /* %s */" % (g["name"], t, a, g["addr"]))
    else:
        gh.append("extern %s;   /* %s */" % (decl(t, g["name"]), g["addr"]))
gh.append("\n/* ---- %d function prototypes ---- */" % len(D["functions"]))
n_sig = 0
for f in sorted(D["functions"], key=lambda x: x["addr"]):
    if f["sig"]:
        # Sozobon hcc is K&R - it rejects ANSI prototypes with typed params, so emit
        # an empty parameter list (the faithful form; see tools/hatari/README.md).
        sig = f["sig"]
        sig_kr = sig[:sig.index("(")] + "()" if "(" in sig else sig
        gh.append("%s;   /* %s */" % (sig_kr, f["addr"])); n_sig += 1
    else:
        gh.append("/* %s  @%s (signature unrecovered) */" % (f["name"], f["addr"]))
gh.append("\n#endif")
open(os.path.join(INC, "simcity.h"), "w").write("\n".join(gh))

# ---- src/: decompiled bodies grouped by address band ----
BANDS = [(0x30000, 0x31c40, "00_crt0_dlibs"),   # crt0, traps, string/mem/long-math, obj helpers
         (0x31c40, 0x3a000, "10_sim_core"),     # init, simulation, disasters, eval, budget
         (0x3a000, 0x43122, "20_ui_render"),    # dialogs, windows, rendering, sprites, sound
         (0x43122, 0x44000, "30_gem_fp_lib")]   # GEMFAST AES/VDI + Sozobon FFP
buckets = {b[2]: [] for b in BANDS}
for f in D["functions"]:
    a = int(f["addr"], 16)
    band = next((b[2] for b in BANDS if b[0] <= a < b[1]), "90_other")
    buckets.setdefault(band, []).append(f)
for band, fs in buckets.items():
    fs.sort(key=lambda x: int(x["addr"], 16))
    lines = ['/* %s.c - auto-generated from Ghidra (pseudo-C, first pass) */' % band,
             '#include "../include/simcity.h"', ""]
    for f in fs:
        lines.append(f["decompile"]); lines.append("")
    open(os.path.join(SRC, band + ".c"), "w").write("\n".join(lines))

print("include/: ghidra_prelude.h, simcity_types.h (%d enums, %d structs), simcity.h (%d globals, %d/%d protos)"
      % (len(D["enums"]), len(D["structs"]), len(D["globals"]), n_sig, len(D["functions"])))
print("src/:", ", ".join("%s.c(%d)" % (b, len(fs)) for b, fs in sorted(buckets.items())))
