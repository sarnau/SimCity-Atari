#!/usr/bin/env python3
"""check_asm_symbols.py - every symbol src/asm/*.s references must be DEFINED by the
reconstruction under exactly that name.

The hand-asm reaches C globals by name.  If the C spells one differently - a hand de-collision
from before mangle_syms existed, a rename that only touched one side - the reference does not
fail loudly.  Sozobon truncates every symbol to 8 characters, so it binds to whatever else
shares the prefix, and the link is silently wrong.  That is what happened to the LZSS codec:
gfxio.s names g_lzss_src / _avail / _state / _ring_pos / _flags / _match_char / _match_len,
data_bss.c defined four of them as g_avail_lzss / g_state_lzss / g_ring_pos_lzss / g_flags_lzss
and the last two not at all, so all seven references truncated to `_g_lzss_` and every one of
them read and wrote g_lzss_src.  Nothing reported it: mangle_syms only sees names the C
defines, so it saw no collision to fix, and LD prints nothing for a reference that resolves.

A name that is only ever referenced can be neither de-collided nor diagnosed after the fact, so
check it at the source: reference in asm, definition in the tree, same spelling.

    python3 recon/check_asm_symbols.py        (make verify-asm-syms)
"""
import glob, os, re, struct, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, ".."))
sys.path.insert(0, HERE)
import mangle_syms, extract_lib as E, gnuas_to_jas

ARCHIVES = [("LIB", "DLIBS.A"), ("LIB", "LIBM.A"),
            ("GEMFST13", "AESFAST.A"), ("GEMFST13", "VDIFAST.A")]
# Assembler mnemonics, directives and register/addressing words are not symbols.
NOT_A_SYMBOL = re.compile(r'^(?:[ad][0-7]|sp|pc|fp|sr|ccr|[bwl]|[sxz]?)$', re.I)


def asm_defined_and_referenced():
    """({name: [where]}, {name: [where]}) - what the asm defines, and what it references."""
    defined, used = {}, {}
    for p in sorted(glob.glob(os.path.join(ROOT, "src", "asm", "*.s"))):
        base = os.path.basename(p)
        for n, l in enumerate(open(p, errors="replace"), 1):
            code = l.partition('|')[0]
            if not code.strip():
                continue
            m = re.match(r'\s*\.globl\s+(\w+)', code)
            if m:
                defined.setdefault(m.group(1), []).append("%s:%d" % (base, n))
                continue
            m = re.match(r'\s*(\w+):', code)
            if m:
                defined.setdefault(m.group(1), []).append("%s:%d" % (base, n))
                code = code.partition(':')[2]
            if code.lstrip().startswith('.'):        # a directive's operands are not calls
                if not re.match(r'\s*\.(long|word|dc)\b', code):
                    continue
            for w in re.findall(r'(?<![\w.%])([A-Za-z_]\w*)', code):
                if NOT_A_SYMBOL.match(w) or w in mangle_syms.KW:
                    continue
                used.setdefault(w, []).append("%s:%d" % (base, n))
    return defined, used


def macros_and_defines():
    """names that look like symbols but are not: the .macro helpers each .s defines for the
    immediate-EA encodings gas has no mnemonic for, and simcity.h's hardware address macros."""
    out = set()
    for p in glob.glob(os.path.join(ROOT, "src", "asm", "*.s")):
        for l in open(p, errors="replace"):
            m = re.match(r'\s*\.macro\s+(\w+)', l)
            if m:
                out.add(m.group(1))
    for l in open(os.path.join(ROOT, "include", "simcity.h")):
        m = re.match(r'\s*#define\s+(\w+)', l)
        if m:
            out.add(m.group(1))
    return out


def main():
    asm_def, asm_use = asm_defined_and_referenced()
    _, recon = mangle_syms._collect()                # every name the reconstruction DEFINES
    lib = set()
    for d, a in ARCHIVES:
        for _, body in E.members(os.path.join(ROOT, "tools", "sozobon", d, a)):
            _, ts, ds, bs, ss = struct.unpack(">HIIII", body[:18])
            sym = body[28 + ts + ds:28 + ts + ds + ss]
            for i in range(0, len(sym) - 13, 14):
                e = sym[i:i + 14]
                typ, = struct.unpack(">H", e[8:10])
                if typ & 0x8000:
                    lib.add(e[:8].rstrip(b"\0").decode('latin1').lstrip('_'))
    # opcodes and macro names look like identifiers; anything the assembler itself knows is not
    # a symbol, and neither is a label the module defines for itself.
    # names the translator redirects to an archive member (gnuas_to_jas.ARCHIVE_ALIASES) are
    # defined - by the member, under its own spelling - so they are not missing.
    aliased = {o.lstrip('_') for o, _ in gnuas_to_jas.ARCHIVE_ALIASES}
    known = recon | asm_def.keys() | lib | macros_and_defines() | aliased
    bad = {}
    for w, where in sorted(asm_use.items()):
        if w in known or w[:1].isupper() or re.match(r'^L\w+$', w):
            continue
        if ('_' + w)[:8] in {('_' + k)[:8] for k in known}:
            bad[w] = (where, "truncates to the same 8 chars as %s"
                      % ", ".join(sorted(k for k in known if ('_' + k)[:8] == ('_' + w)[:8])))
        else:
            bad[w] = (where, "not defined anywhere in the tree")
    # instruction mnemonics slip through the operand scan; drop anything that is not a plausible
    # SimCity identifier (mnemonics are short and have no underscore).
    bad = {w: v for w, v in bad.items() if '_' in w}
    for w, (where, why) in bad.items():
        print("  %-26s %-52s %s" % (w, why, " ".join(where[:3])))
    print("\n%d asm-referenced symbol(s) the reconstruction does not define under that name"
          % len(bad))
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
