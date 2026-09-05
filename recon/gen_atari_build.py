#!/usr/bin/env python3
"""Emit an 8.3 / GEMDOS-safe flat build tree of the reconstruction so the Sozobon
toolchain can compile it under Hatari (see tools/hatari/).

TOS is 8.3-filename + uppercase and Sozobon's cpp searches the current dir for
quoted #includes, so we: (1) give every module a unique <=8-char basename,
(2) put headers + sources flat in one dir, (3) rewrite the 3 include lines to
bare 8.3 header names.  A Sozobon-syntax MAKEFILE with a compile-check rule
(hcc + jas per module, ignore-errors, ECHO markers) is emitted too.

Usage: python3 recon/gen_atari_build.py <outdir>   (run from repo root)
"""
import os, re, sys, shutil
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import mangle_syms                       # unique <=8-char symbol names (Sozobon truncates to 8)

OUT = sys.argv[1] if len(sys.argv) > 1 else "build/atari"
MANGLE = mangle_syms.build_map()         # {full symbol -> Qxxx} for colliding reconstruction symbols

# C modules to build (mirrors the host Makefile CMODULES; asm handled separately)
CMODULES = """boot bridge budget_dialog build city_dialogs cityfile dialog disasters
toolart edit_window eval evaluation fileutil finance format frontend graphs history map_view
map_window mapscan menu messages notice objtree overlays problems protection
rci scheduler sim_init sound special_zones spritedraw sprites terraform
viewbox
traffic window window_events zone_build zones
data_bss data_art
crt0data blitmask tileanim minimask linecol""".split()

# header 8.3 renames (source name -> GEMDOS name)
HDRS = {
    "simcity.h":        "simcity.h",
    "simcity_types.h":  "sctypes.h",
    "ghidra_prelude.h": "prelude.h",
}

def short(name):
    """unique <=8 char basename for a module"""
    return name[:8]

# guarantee uniqueness of the 8.3 mapping
seen = {}
for m in CMODULES:
    s = short(m)
    if s in seen:
        sys.exit("8.3 collision: %s and %s both -> %s" % (seen[s], m, s))
    seen[s] = m

os.makedirs(OUT, exist_ok=True)
for f in os.listdir(OUT):
    if f.lower().endswith((".c", ".h", ".s")) or f == "MAKEFILE":
        os.remove(os.path.join(OUT, f))

# Sozobon hcc is a K&R compiler: it REJECTS ANSI `(void)` parameter lists
# (`int f(void)` and `void (*p)(void)` both fail "expect )").  The original 1990
# Sozobon source would have used empty K&R param lists, so down-convert the
# reconstruction's ANSI `(void)` params to `()` for the Atari build.  A leading
# identifier/`)` plus a trailing `;{,)=` marks a parameter list; the 4 value-
# discarding casts `(void)expr` (followed by an operand) are left untouched.
VOID_PARAM = re.compile(r'([A-Za-z0-9_)])(\s*)\(void\)(?=\s*[;{,)=])')

def sozobon_dialect(text):
    return VOID_PARAM.sub(r'\1\2()', text)

def rewrite_includes(text):
    # "../include/simcity.h" -> "simcity.h" ; sub-headers -> 8.3 names
    text = text.replace('"../include/simcity.h"', '"simcity.h"')
    text = text.replace('"simcity_types.h"',  '"%s"' % HDRS["simcity_types.h"])
    text = text.replace('"ghidra_prelude.h"', '"%s"' % HDRS["ghidra_prelude.h"])
    return mangle_syms.apply_c(sozobon_dialect(text), MANGLE)   # de-collide 8-char symbols

# headers
for src, dst in HDRS.items():
    t = open(os.path.join("include", src)).read()
    open(os.path.join(OUT, dst.upper()), "w").write(rewrite_includes(t))

# Sozobon system header used by the sources (osbind.h mnemonics: Physbase(), Fopen(), ...);
# staged flat so the quoted #include "osbind.h" resolves in the cwd like every other header.
import shutil
shutil.copy("tools/sozobon/INCLUDE/OSBIND.H", os.path.join(OUT, "OSBIND.H"))

# sources -> <SHORT>.C
namemap = {}
for m in CMODULES:
    t = open(os.path.join("src", m + ".c")).read()
    dst = short(m).upper() + ".C"
    namemap[m] = short(m)
    open(os.path.join(OUT, dst), "w").write(rewrite_includes(t))

# Sozobon MAKEFILE: compile-check every module (hcc -> jas), never stop on error
B = r"C:\SOZOBON\BIN"
lines = ["B = %s" % B, "", "check :"]
# NO_COPY_PROTECTION=1 (or any other -D in HCCDEFS) reaches every module - see the note on the
# macro in include/simcity.h.  Empty by default; the byte-identical build needs it empty.
_defs = os.environ.get("HCCDEFS", "")
if os.environ.get("NO_COPY_PROTECTION"):
    _defs = (_defs + " -DNO_COPY_PROTECTION").strip()
if _defs:
    print("hcc defines: %s  (this build is NOT the shipped binary)" % _defs)
for m in CMODULES:
    s = short(m).upper()
    lines.append("\t$B\\ECHO.TTP %s" % s)
    lines.append("\t-$B\\HCC.TTP %s%s.C" % (_defs + " " if _defs else "", s))   # compile-check = does hcc accept it
lines.append("\t$B\\ECHO.TTP CHECK_DONE")
open(os.path.join(OUT, "MAKEFILE"), "w").write("\n".join(lines) + "\n")

# The FFP routines are not reconstruction: they are library code, and the game
# linked the same library (link.sh already passes LIBM.A to LD).  Stage the five
# members that hold the ten fp_* functions so the object set the measure sees is
# the object set the program is built from.
import extract_lib
FFP_MEMBERS = ["fpcmp.o", "fpconv.o", "fpdiv.o", "fpadd.o", "fpmul.o"]
_lib = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))),
                    "tools", "sozobon", "LIB", "LIBM.A")
_got = 0
for _name, _body in extract_lib.members(_lib):
    if _name in FFP_MEMBERS:
        open(os.path.join(OUT, _name[:-2].upper()[:8] + ".O"), "wb").write(_body)
        _got += 1
if _got != len(FFP_MEMBERS):
    sys.exit("LIBM.A: wanted %d FFP members, staged %d" % (len(FFP_MEMBERS), _got))

print("emitted %d modules + %d headers -> %s" % (len(CMODULES), len(HDRS), OUT))
print("8.3 map:", ", ".join("%s->%s" % (m, short(m)) for m in CMODULES if m != short(m)))
