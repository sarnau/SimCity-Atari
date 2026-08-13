#!/usr/bin/env python3
"""mangle_syms.py - give the reconstruction's symbols unique <=8-char names for the Sozobon link.

Sozobon's object format truncates every symbol to 8 chars INCLUDING the leading `_`, so any two
reconstruction symbols that share a 7-significant-char prefix (`sound_silence_super` vs `sound_stop`
-> both `_sound_s`) collapse to one address in the linker and silently misdirect calls (this is the
runtime `sound_stop()`-recurses-forever crash, and the ~468 `Double def` link warnings).

Fix: a build-time rename.  We collect every symbol the reconstruction DEFINES (functions + file-scope
globals in src/*.c, plus the hand-asm exports in src/asm/*.s) - never the dLibs/GEMFAST/FFP archive
symbols we only *call* - group them by their 8-char truncation, and for each colliding group keep one
name and rename the rest to a unique `Q<hex>` (which no real symbol or archive symbol starts with).
The SAME deterministic map is applied to the staged C (gen_atari_build.py) and to the translated asm
units ASMJAS.S / SNDREG.S (link.sh), so a C call and its asm target stay in agreement.

Only staged build copies are touched; the readable src/ tree keeps its real names.
"""
import os, re, glob

ROOT = os.path.normpath(os.path.join(os.path.dirname(__file__), ".."))
KW = set("if else for while switch return do sizeof case default typedef struct union enum static "
         "extern const volatile register goto break continue unsigned signed void char short int "
         "long float double".split())

def _collect():
    """the reconstruction's defined symbols, split into (callable, all).

    callable = functions + hand-asm exports (a collision here MISDIRECTS A CALL -> wild jump).
    all      = callable + file-scope data globals."""
    callable_, data = set(), set()
    for f in glob.glob(os.path.join(ROOT, "src", "*.c")):
        for l in open(f):
            if l[:1] in (' ', '\t', '\n', '#', '/', '*', '{', '}'):   # not a column-0 definition
                continue
            m = re.match(r'[A-Za-z_][\w ]*?[ \t\*]([a-z_]\w+)\s*\(', l)        # RET name(  (function)
            if m and m.group(1) not in KW:
                callable_.add(m.group(1)); continue
            m = re.match(r'(?:[A-Za-z_]\w*[\s\*]+)+([a-z_]\w+)\s*(?:\[|=|;)', l)  # global object
            if m and m.group(1) not in KW:
                data.add(m.group(1))
    for f in glob.glob(os.path.join(ROOT, "src", "asm", "*.s")):
        for l in open(f):
            m = re.match(r'\s*\.globl\s+(\w+)', l)
            if m:
                callable_.add(m.group(1).lstrip('_'))
    return callable_, callable_ | data

def build_map():
    """{full name -> unique <=8-char mangled name}.  Deterministic.

    Sozobon LD also has a fixed symbol-table capacity, so de-colliding *every* symbol overflows it.
    We only disambiguate collision groups that contain a CALLABLE symbol - those misdirect calls
    (the fatal `sound_stop` recursion class).  Pure data<->data collisions stay merged (a latent
    wrong-address bug, but not a crash) to stay under the table limit."""
    from collections import defaultdict
    callable_, allsym = _collect()
    groups = defaultdict(list)
    for n in allsym:
        groups[('_' + n)[:8]].append(n)        # linker key: '_'+name truncated to 8 chars
    mp, n = {}, 0
    for key in sorted(groups):
        names = sorted(groups[key])
        if len(names) < 2 or not any(x in callable_ for x in names):
            continue                            # unique already, or a benign data<->data collision
        for nm in names[1:]:                    # keep names[0]; rename the rest
            mp[nm] = "Q%03x" % n; n += 1
    return mp

def apply_c(text, mp):
    """rewrite C identifiers (bare names) to their mangled form."""
    if not mp:
        return text
    rx = re.compile(r'\b(' + '|'.join(re.escape(k) for k in sorted(mp, key=len, reverse=True)) + r')\b')
    return rx.sub(lambda m: mp[m.group(1)], text)

def apply_asm(text, mp):
    """rewrite `_name` asm symbols (defs and refs) to `_mangled`."""
    if not mp:
        return text
    rx = re.compile(r'(?<![\w.])_(' + '|'.join(re.escape(k) for k in sorted(mp, key=len, reverse=True)) + r')\b')
    return rx.sub(lambda m: '_' + mp[m.group(1)], text)

if __name__ == "__main__":
    mp = build_map()
    print("mangling %d colliding symbols across %d collision groups" %
          (len(mp), len(set(('_'+k)[:8] for k in mp))))
    for k in list(sorted(mp))[:12]:
        print("  %-24s -> %s" % (k, mp[k]))
