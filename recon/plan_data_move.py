#!/usr/bin/env python3
"""plan_data_move.py <objdir> - which definitions in the catch-all data files
belong in which module source, and where in it.

src/data.c and src/data_art.c are a re-split: they gather ~50KB of tables that
the original spread across twenty-odd object files.  data_layout.py says which
module owns each named DATA symbol; this reads the two files, matches each
top-level definition to a symbol, and reports the move.  Dry run only.
"""
import importlib.util, json, os, re, sys, collections

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
spec = importlib.util.spec_from_file_location("dl", os.path.join(REPO, "recon", "data_layout.py"))
dl = importlib.util.module_from_spec(spec)
sys.argv = ["data_layout.py", sys.argv[1]]
spec.loader.exec_module(dl)

MOD = dl.symbol_module()
ADDR = dl.symbol_addr()

# module .O  ->  source file
OBJ2SRC = {}
for f in sorted(os.listdir(os.path.join(REPO, "src"))):
    if f.endswith(".c"):
        OBJ2SRC[(os.path.splitext(f)[0][:8].upper() + ".O")] = f

DEFRE = re.compile(r'^(?:static\s+)?[A-Za-z_][A-Za-z0-9_]*\s*\**\s*([A-Za-z_][A-Za-z0-9_]*)\s*(?:\[[^\]]*\])*\s*=')


def defs_of(path):
    """(name, text) for each top-level definition, comments attached"""
    lines = open(path).read().split("\n")
    out, i, pend = [], 0, []
    while i < len(lines):
        m = DEFRE.match(lines[i])
        if not m:
            pend = (pend + [lines[i]]) if lines[i].strip().startswith(("/*", "*", "//")) or not lines[i].strip() else []
            i += 1
            continue
        start = i
        depth = lines[i].count("{") - lines[i].count("}")
        while depth > 0 or not lines[i].rstrip().endswith(";"):
            i += 1
            if i >= len(lines):
                break
            depth += lines[i].count("{") - lines[i].count("}")
        out.append((m.group(1), pend + lines[start:i + 1]))
        pend = []
        i += 1
    return out


plan = collections.defaultdict(list)
unknown = []
for src in ("data.c", "data_art.c"):
    for name, text in defs_of(os.path.join(REPO, "src", src)):
        mod = MOD.get(name)
        a = ADDR.get(name)
        if mod is None or a is None:
            unknown.append((src, name))
            continue
        plan[mod].append((a, name, src, len(text)))

print("definitions to move, by destination module:\n")
tot = 0
for mod in sorted(plan, key=lambda m: min(x[0] for x in plan[m])):
    rows = sorted(plan[mod])
    tot += len(rows)
    print("  %-14s -> %-22s %2d defs   0x%05x..0x%05x"
          % (mod, OBJ2SRC.get(mod, "?"), len(rows), rows[0][0], rows[-1][0]))
    for a, n, s, ln in rows[:4]:
        print("        0x%05x %-32s (from %s)" % (a, n, s))
    if len(rows) > 4:
        print("        ... %d more" % (len(rows) - 4))
print("\n%d definitions placed, %d unmatched" % (tot, len(unknown)))
for s, n in unknown[:15]:
    print("   UNMATCHED %-34s (%s)" % (n, s))
