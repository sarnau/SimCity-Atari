#!/usr/bin/env python3
"""gen_unique_names.py - propose collision-free names for the Sozobon 7-char limit.

Only the first 7 characters of an EXTERNAL identifier are significant (DOC/REL12.TXT), so any two
externally-linked names sharing them become one symbol at link time.  This proposes a rename for
every colliding symbol so the source itself is unambiguous - retiring the build-time Q-mangling,
which made link maps and crash traces unreadable (`_Q0d4` instead of `task_scheduler`).

Naming rule: the shared family prefix is what wastes the significant characters, so the
distinguishing token is moved to the front and the family word becomes the suffix -
`update_map_sliders` -> `map_sliders_update`, `draw_minimap_power` -> `minimap_power_draw`.
That keeps every word of the original meaning, just reordered.  If the first 7 still collide, an
increasingly compressed form is tried, and a numeric suffix is the last resort.

Symbols the hand-asm references keep their names where possible (renaming those also means
renaming in src/asm/*.s AND in Ghidra, which verify_asm.py resolves against).

  python3 recon/gen_unique_names.py [--json out.json]
"""
import re, os, sys, glob, json
from collections import defaultdict

ROOT = os.path.normpath(os.path.join(os.path.dirname(__file__), ".."))
KW = set("if else for while switch return do sizeof case default typedef struct union enum static "
         "extern const volatile register goto break continue unsigned signed void char short int "
         "long float double".split())
FUNC = re.compile(r'^[A-Za-z_][\w \t\*]*?[\s\*]([a-z_]\w+)\s*\(')
GLOB = re.compile(r'^(?:[A-Za-z_]\w*[\s\*]+)+([a-z_]\w+)\s*(?:\[[^;]*\])?\s*(?:=|;)')
KEY = lambda n: ('_' + n)[:8]        # what the linker actually compares


def collect():
    ext, static_, asm = set(), set(), set()
    for p in glob.glob(os.path.join(ROOT, "src", "*.c")):
        for l in open(p):
            if not l or l[0] in ' \t':
                continue
            body = l[7:] if l.startswith('static ') else l
            mf, mg = FUNC.match(body), GLOB.match(body)
            name = None
            if mf and mf.group(1) not in KW and not body.strip().endswith(';'):
                name = mf.group(1)
            elif mg and mg.group(1) not in KW:
                name = mg.group(1)
            if name:
                (static_ if l.startswith('static ') else ext).add(name)
    for p in glob.glob(os.path.join(ROOT, "src", "asm", "*.s")):
        for l in open(p):
            code = l.split('|', 1)[0]
            m = re.match(r'\s*\.globl\s+(\w+)', code)
            if m:
                ext.add(m.group(1).lstrip('_'))
            for t in re.findall(r'[A-Za-z_]\w*', code):
                asm.add(t.lstrip('_'))
    return ext, static_, asm


def candidates(name):
    """progressively more compressed renames, meaning preserved, distinguisher first"""
    w = name.split('_')
    g = w[0] == 'g'                       # keep the g_ prefix convention for globals
    core = w[1:] if g else w
    if len(core) < 2:
        return []
    pre = 'g_' if g else ''
    out = []
    # 1. family word to the back:  update_map_sliders -> map_sliders_update
    out.append(pre + '_'.join(core[1:] + [core[0]]))
    # 2. same, family word abbreviated to 3
    out.append(pre + '_'.join(core[1:] + [core[0][:3]]))
    # 3. drop the family word entirely
    out.append(pre + '_'.join(core[1:]))
    # 4. distinguisher first, family word initial appended
    out.append(pre + '_'.join(core[1:]) + '_' + core[0][0])
    # 5. squeeze the distinguishing words together, family word kept readable
    out.append(pre + '_'.join(c[:5] for c in core[1:]) + '_' + core[0][:3])
    return [o for o in out if o and o != name]


def main():
    ext, static_, asm = collect()
    allnames = ext | static_
    groups = defaultdict(list)
    for n in ext:
        groups[KEY(n)].append(n)
    groups = {k: sorted(v) for k, v in groups.items() if len(v) > 1}

    taken = {KEY(n) for n in allnames}          # every key currently in use
    mapping, deferred = {}, []
    for key in sorted(groups):
        names = groups[key]
        asm_here = [n for n in names if n in asm]
        if len(asm_here) > 1:
            deferred.append((key, names, asm_here))   # needs .s + Ghidra edits too
            continue
        keeper = asm_here[0] if asm_here else min(names, key=len)
        for n in names:
            if n == keeper:
                continue
            new = None
            for cand in candidates(n):
                if KEY(cand) not in taken and cand not in allnames:
                    new = cand
                    break
            if new is None:                          # last resort: numeric suffix
                base = n[:6]
                for i in range(2, 99):
                    cand = "%s%d_%s" % (base[:5], i, n.split('_')[-1])
                    if KEY(cand) not in taken and cand not in allnames:
                        new = cand
                        break
            if new:
                taken.discard(KEY(n))
                taken.add(KEY(new))
                mapping[n] = new
    print("external symbols: %d   colliding groups: %d" % (len(ext), len(groups)))
    print("renames proposed: %d" % len(mapping))
    print("deferred (2+ asm-referenced members - need src/asm/*.s + Ghidra renames): %d groups"
          % len(deferred))
    for k, names, a in deferred:
        print("   %-9s asm=%s" % (k, ",".join(a)))
    # verify the proposal really is collision-free
    final = {mapping.get(n, n) for n in ext}
    keys = defaultdict(list)
    for n in final:
        keys[KEY(n)].append(n)
    bad = {k: v for k, v in keys.items() if len(v) > 1}
    print("\nAFTER renaming, colliding groups remaining: %d" % len(bad))
    for k, v in list(bad.items())[:8]:
        print("   %-9s %s" % (k, v))
    if "--json" in sys.argv:
        json.dump(mapping, open(sys.argv[sys.argv.index("--json") + 1], "w"), indent=1)
    print("\nsample:")
    for n in sorted(mapping)[:15]:
        print("   %-32s -> %s" % (n, mapping[n]))


main()
