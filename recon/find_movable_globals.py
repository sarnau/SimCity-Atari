#!/usr/bin/env python3
"""find_movable_globals.py - list file-scope globals that only ONE function uses.

Such a global can become a function-scope `static`: identical storage and lifetime, but it stops
being an external symbol.  That matters here because Sozobon only treats the first 7 characters of
an external name as significant (so near-identical names silently merge onto one address) and its
LD has a hard 1000-entry symbol table - see docs/RUNNABLE-BUILD.md.

A global is NOT movable if any of these hold; the report says which:
  asm-ref          the hand-written assembly references it.  src/asm/*.s uses BARE names - the
                   leading `_` is added later by gnuas_to_jas.py - so the check must look for the
                   plain identifier, NOT `_name`.  (Missing this cost a link break: g_mapgen_rng /
                   g_sprite_rng / g_draw_* / g_cursor_box_blink came back as `Undef _g_mapge`.)
                   Comments (`| ...`) are stripped first so prose can't create false blocks.
  in-initializer   some static initializer takes its address (a pointer table), so it must keep a
                   fixed definition.  This scans EVERY static initializer - file-scope globals and
                   function-scope statics alike - because an earlier cleanup pass may already have
                   moved the referencing table inside a function, which would otherwise hide it.
  header-macro     a header #define expands to it (moving it would break the macro's users).

Usage:  python3 recon/find_movable_globals.py            # human-readable report
        python3 recon/find_movable_globals.py --json F   # also write the candidate list to F
"""
import re, os, glob, sys, json

ROOT = os.path.normpath(os.path.join(os.path.dirname(__file__), ".."))
SRC = sorted(glob.glob(os.path.join(ROOT, "src", "*.c")))
HDRS = sorted(glob.glob(os.path.join(ROOT, "include", "*.h")))
ASM = sorted(glob.glob(os.path.join(ROOT, "src", "asm", "*.s")))

# Deliberately kept global regardless of use count (project policy).
KEEP_GLOBAL = {"g_screen_base", "g_screen_rect"}      # the two screen variables

KW = set("if else for while switch return do sizeof case default typedef struct union enum "
         "static extern const volatile register goto break continue unsigned signed void char "
         "short int long float double".split())

GLOBAL_RE = re.compile(r'^(?:[A-Za-z_]\w*[\s\*]+)+([a-z_]\w+)\s*(?:\[[^;]*\])?\s*(?:=|;)')
FUNC_RE = re.compile(r'^[A-Za-z_][\w \t\*]*?[\s\*]([a-z_]\w+)\s*\(')


def asm_referenced():
    """every identifier the hand-asm mentions in CODE (comments stripped).

    src/asm/*.s is GNU-as source written with BARE symbol names (`movea.l #g_map_offscreen,%a0`);
    gnuas_to_jas.py prefixes `_` only when emitting the Sozobon unit.  So match plain identifiers,
    and also accept an explicit `_name` in case a listing ever spells it that way."""
    names = set()
    for path in ASM:
        for line in open(path):
            code = line.split('|', 1)[0]          # drop the GNU-as comment
            for tok in re.findall(r'[A-Za-z_]\w*', code):
                names.add(tok.lstrip('_'))
    return names


def parse_file(path):
    lines = open(path).read().splitlines()
    globals_here, funcs = {}, {}
    i, n, cur, depth, started = 0, len(lines), None, 0, False
    while i < n:
        l = lines[i]
        if cur is None and l and l[0] not in ' \t':
            mf, mg = FUNC_RE.match(l), GLOBAL_RE.match(l)
            if mf and mf.group(1) not in KW and not l.strip().endswith(';'):
                cur, depth, started = mf.group(1), 0, False
                funcs.setdefault(cur, set())
            elif mg and mg.group(1) not in KW:
                j, text = i, l
                while not re.search(r';\s*(/\*.*)?$', text.split('//')[0]) and j + 1 < n:
                    j += 1
                    text += "\n" + lines[j]
                globals_here[mg.group(1)] = (i + 1, text)
                i = j + 1
                continue
        if cur is not None:
            funcs[cur].update(re.findall(r'[A-Za-z_]\w*', l))
            depth += l.count('{')
            started = started or '{' in l
            depth -= l.count('}')
            if started and depth <= 0:
                cur = None
        i += 1
    return globals_here, funcs


def main():
    defs, uses = {}, {}
    for p in SRC:
        g, f = parse_file(p)
        for name, (ln, text) in g.items():
            defs[name] = (p, ln, text)
        for fn, idents in f.items():
            for t in idents:
                uses.setdefault(t, set()).add((os.path.basename(p), fn))

    # every static initializer's text, from anywhere (file scope OR inside a function), so an
    # address-taking pointer table still blocks its targets after it has been moved into a function
    init_text = []
    for p in SRC:
        src = open(p).read()
        for m in re.finditer(r'\bstatic\b[^;{]*=\s*', src):
            seg = src[m.end():]
            end = seg.find(';')
            init_text.append(seg[:end if end >= 0 else 400])
    all_inits = "\n".join(init_text)

    asm_names = asm_referenced()
    hdr = "\n".join(open(h).read() for h in HDRS)
    macro_bodies = " ".join(re.findall(r'^\s*#\s*define\s+\w+(?:\([^)]*\))?(.*)$', hdr, re.M))
    macro_names = set(re.findall(r'[A-Za-z_]\w*', macro_bodies))

    movable, blocked = [], []
    for name, (path, ln, text) in sorted(defs.items()):
        u = uses.get(name, set())
        if len(u) != 1 or name in KEEP_GLOBAL:
            continue
        usefile, usefunc = next(iter(u))
        why = []
        if name in asm_names:
            why.append("asm-ref")
        if name in macro_names:
            why.append("header-macro")
        # ANY mention inside a static initializer is an address reference: a global is not a
        # compile-time constant, so it can only appear there via `&x`, or by array/function decay
        # (`(void*)sprite_train_frames` - no `&`, which an `&`-only check would miss).
        if re.search(r'\b%s\b' % re.escape(name), all_inits):
            why.append("addr-in-static-init")
        else:
            for oname, (_, _, otext) in defs.items():
                if oname != name and re.search(r'\b%s\b' % re.escape(name), otext):
                    why.append("in-initializer(%s)" % oname)
                    break
        rec = dict(name=name, deffile=os.path.basename(path), defline=ln,
                   usefile=usefile, usefunc=usefunc, text=text)
        (blocked if why else movable).append((rec, why) if why else rec)

    print("globals defined: %d" % len(defs))
    print("single-use and MOVABLE: %d" % len(movable))
    print("single-use but BLOCKED: %d" % len(blocked))
    print("kept global by policy:  %s" % ", ".join(sorted(KEEP_GLOBAL)))
    if blocked:
        print("\nBLOCKED:")
        for rec, why in blocked:
            print("   %-30s %s" % (rec['name'], ",".join(why)))
    if movable:
        byf = {}
        for c in movable:
            byf.setdefault(c['usefile'], []).append(c)
        print("\nMOVABLE:")
        for f in sorted(byf):
            print("  %s (%d)" % (f, len(byf[f])))
            for c in sorted(byf[f], key=lambda x: (x['usefunc'], x['name'])):
                print("     %-32s -> %s()" % (c['name'], c['usefunc']))
    if "--json" in sys.argv:
        out = sys.argv[sys.argv.index("--json") + 1]
        json.dump(movable, open(out, "w"), indent=1)
        print("\nwrote %s (%d candidates)" % (out, len(movable)))


if __name__ == "__main__":
    main()
