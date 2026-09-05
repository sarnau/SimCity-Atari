#!/usr/bin/env python3
"""gnuas_to_jas.py - translate the byte-exact GNU-as hand-asm (src/asm/*.s) into Sozobon
`jas` syntax so it can be assembled to linkable .o for the runnable build (tools/stemu/link.sh).

This is for the *runnable* track, NOT the byte-exact one: `jas` output need only be
functionally equivalent (verify_asm.py still checks the originals).  Rules, all discovered
empirically against the JAS that ships in tools/sozobon:
  * registers lose the `%` (%d0 -> d0, %sp -> sp)
  * every known global symbol (function / global var from ghidra_export.json) gets a leading
    `_` (Sozobon C ABI); file-local labels (Lxxx, and the routine-internal ones) do not
  * `(disp,reg[,idx])` -> `disp(reg[,idx])`
  * branch size suffix `.s` is dropped (it crashes JAS; jas auto-sizes)
  * `.word 0xXXXX[, 0xYYYY]  | <real instr>` hand-encodings become the real instruction from
    the comment (jas encodes immediate-EA itself); a `.word` whose comment is NOT an instruction
    (e.g. a Line-A opcode) stays as data (`dc.w`)
  * absolute-address `jsr/jmp 0xADDR.l` -> `jsr/jmp _symbol` via the Ghidra address map
  * `.long a,b,..` -> `dc.l a,b,..`;  `.globl`/`.text` unchanged
  * hex immediates -> decimal (jas hex form differs); output uses CRLF

All the asm is concatenated into ONE unit (labels are module-prefixed to stay unique) so the
link stays under Sozobon LD's ~46-object limit.

Usage:  python3 recon/gnuas_to_jas.py > build/asm_jas.s   (or a path arg)
"""
import os, re, sys, json, glob, collections

HERE = os.path.dirname(__file__)
ROOT = os.path.normpath(os.path.join(HERE, ".."))
EXPORT = os.path.join(HERE, "ghidra_export.json")

def load_syms():
    d = json.load(open(EXPORT))
    name2addr, addr2name = {}, {}
    for f in d["functions"]:
        a = int(f["addr"], 16); name2addr[f["name"]] = a; addr2name[a] = f["name"]
    for g in d["globals"]:
        a = int(g["addr"], 16); name2addr.setdefault(g["name"], a); addr2name.setdefault(a, g["name"])
    return name2addr, addr2name

GLOBALS, ADDR2NAME = load_syms()
# The export names a symbol the way Ghidra does.  Where we had to rename one to keep 8-char
# DRI names distinct - cover_glyphs_min for minimap_coverage_glyphs, which otherwise shares
# _minimap with minimap_overlay_mask_top and would have its storage MERGED - the export has
# never heard of the new name, and an asm reference to it would go out unprefixed and never
# resolve.  include/simcity.h declares every such global with its address, so read it too.
for _l in open(os.path.join(ROOT, "include", "simcity.h")):
    _m = re.match(r'^extern\s+[^;]*?\b(\w+)\s*(?:\[[^\]]*\])*\s*;\s*/\* (0x[0-9A-Fa-f]+)', _l)
    if _m:
        GLOBALS.setdefault(_m.group(1), int(_m.group(2), 16))

def dec(m):                                   # 0xNN / -0xNN immediate -> decimal
    s = m.group(0)
    return str(int(s, 16))

def regs(t):                                  # strip % from registers
    return re.sub(r'%(sr|ccr|usp|[ad][0-7]|sp|pc|fp)', r'\1', t)

BR = r'b(ra|sr|hi|ls|cc|cs|ne|eq|vc|vs|pl|mi|ge|lt|gt|le|hs|lo)'
def branch_size(t):
    """drop .s/.b/.l from a branch, but KEEP .w.

    JAS crashes on `.s` and `.b` and has no `.l`, so those have to go and it sizes the branch
    itself.  `.w` it accepts, and keeping it matters: where the source says `blt.w` the original
    really does have a word branch, and letting JAS pick the short form makes the routine two
    bytes smaller than the shipped one (libgem.s's fsel_exinput, and its tail)."""
    return re.sub(r'\b(%s)\.[bsl]\b' % BR, r'\1', t)

def dispmode(t):                              # (disp,reg[,idx]) -> disp(reg[,idx])
    return re.sub(r'\(\s*(-?\w+)\s*,\s*(a[0-7]|sp|pc)((?:\s*,\s*[ad][0-7]\.[wl])?)\s*\)',
                  r'\1(\2\3)', t)

def underscore(t):                            # prefix known global symbols with _
    def repl(m):
        w = m.group(0)
        return "_" + w if w in GLOBALS else w
    return re.sub(r'(?<![\w.])[A-Za-z_]\w*', repl, t)

def abs_call(t):                              # jsr/jmp 0xADDR.l -> jsr/jmp _symbol
    def repl(m):
        op, addr = m.group(1), int(m.group(2), 16)
        nm = ADDR2NAME.get(addr)
        return "%s\t_%s" % (op, nm) if nm else m.group(0)
    return re.sub(r'\b(jsr|jmp|lea|pea|move\.\w)\s+0x0*([0-9a-fA-F]+)\.l', repl, t)

# A conditional/unconditional branch (never bsr, which is a call) to an ABSOLUTE address is the
# hand-asm's "branch to a neighbouring function's return tail" idiom (e.g. connect.s does
# `bcs <func>-2`, landing on a bare `rts`).  Those targets have no label of their own, so this
# gives them the file's own label spelling - `L<addr>`, which is how these .s files name every
# label - so two of connect.s's three already exist; split_into_objects plants the third on the
# preceding routine's final `rts`, which is the instruction at that address.  Getting the real target back matters:
# routing them to a shared shim at the end of the unit made every one of them a 4-byte bcs.w
# where the original has a 2-byte bcs.s, and added the shim itself.  A unit that ends up with
# no such routine to plant on falls back to the shim (see SHIMS).
# (Verified: every such target in the ported modules is a `4e75` rts; only connect.s has any.)
BRC = r'b(ra|hi|ls|cc|cs|ne|eq|vc|vs|pl|mi|ge|lt|gt|le|hs|lo)'
def abs_branch(t):
    # BRC carries a group of its own, so the address is group 3, not group 2.
    return re.sub(r'\b(%s)(?:\.[bwsl])?\s+0x0*([0-9a-fA-F]+)' % BRC,
                  lambda m: "%s\tL%s" % (m.group(1), m.group(3).lower()), t)

INSTR = re.compile(r'^\s*[a-z][a-z0-9]*(\.[bwl])?\s', re.I)

def _movep(dreg, areg, disp, opmode):
    """MOVEP as its two literal opcode words - see the JAS BUG note in translate_line."""
    d = int(disp)
    if not -0x8000 <= d < 0x8000:
        raise SystemExit("gnuas_to_jas: movep displacement %d out of range" % d)
    return 'dc.w\t%d,%d' % ((int(dreg) << 9) | (opmode << 6) | 0x08 | int(areg), d)


# The AES parameter block and the two routines that marshal into it belong to aescomn.o, and
# aescomn.o is in the link at its own address now.  Our copies exist only so build_prg can lay
# those bytes down; referring to the MEMBER's instead lets ASM_SKIP drop ours and stops the
# 64-byte block being allocated twice.  The reference has to use the ARCHIVE's spelling: its
# code labels carry no leading underscore (and it calls our aes_call2 `aes_call`), while its
# data keeps one (`_aespb` for what we call aes_pblock).  Applied after underscore(), longest
# name first so aes_call2 is not eaten by the aes_call rule.  recon/check_asm_symbols.py reads
# this table too - these names ARE defined, just by the member rather than by us.
ARCHIVE_ALIASES = [("_aes_call2", "aes_call"),
                   ("_aes_pblock", "_aespb"),
                   ("_aes_call",  "aes_do")]

def translate_line(l, prefix):
    # split off the '|' comment (but keep it if it's a .word real-instruction)
    code, _, comment = l.partition('|')
    code = code.rstrip()
    if not code.strip():
        return None                            # comment-only / blank -> drop
    # .word hand-encoding: use the real instruction from the comment when present
    m = re.match(r'^(\s*)((?:\w+:\s*)?)\.word\s+0x[0-9a-fA-F, x]+$', code + ' ')
    if code.lstrip().startswith('.word') or re.search(r':\s*\.word', code):
        instr = comment.strip()
        instr = re.sub(r'\s+\([^)]*\)\s*$', '', instr)   # drop a trailing "(note)" after the instr
        if INSTR.match(instr):                 # comment is a real instruction -> emit it
            indent = re.match(r'^\s*', code).group(0)
            lbl = re.match(r'^\s*(\w+:)', code)
            code = indent + ((lbl.group(1) + '\t') if lbl else '') + instr
        else:                                  # data word (Line-A etc.) -> dc.w
            code = re.sub(r'\.word', 'dc.w', code)
    # directive fixups
    code = re.sub(r'\.long\b', 'dc.l', code)
    code = re.sub(r'\.byte\b', 'dc.b', code)
    code = re.sub(r'\.dc\.([bwl])\b', r'dc.\1', code)
    # gas writes an absolute-long jmp/jsr as "jsr sym.l" to stop it choosing the shorter
    # PC-relative form.  Drop the suffix: jas DOES understand it, and that is the problem -
    # on a symbol defined in the same unit it emits `4eb9 0000 0000` with an UNDEFINED-symbol
    # relocation instead of the symbol's own offset, and LD resolves an undefined symbol to 0
    # without a word (see docs/RUNNABLE-BUILD.md), so the call goes to address 0.  Without the
    # suffix jas assembles an intra-unit `jsr sym` as a PC-relative `bsr.w` (4 bytes, not the
    # original's 6) and an external one as absolute long, both correct.
    code = re.sub(r'\b(jmp|jsr)(\s+)([A-Za-z_]\w*)\.l\b', r'\1\2\3', code)
    # "0.w(An)" is the gas spelling that stops it folding a zero displacement away; jas does
    # not fold in the first place, so plain "0(An)" assembles to the same four bytes.
    code = re.sub(r'\b0\.w\(', '0(', code)
    # instruction-level fixups
    code = abs_call(code)
    code = abs_branch(code)                                 # b<cc> 0xADDR (return-tail) -> shared rts shim
    code = branch_size(code)                                # drop branch size suffix (.b/.w/.s/.l)
    code = re.sub(r'\blink\.w\b', 'link', code)             # LINK is word-only; JAS rejects the .w suffix
    code = regs(code)
    code = dispmode(code)
    code = re.sub(r'-?0x[0-9a-fA-F]+', dec, code)            # hex -> decimal
    # JAS BUG: the static bit-ops on a DATA REGISTER (btst/bchg/bclr/bset #n,dR) are emitted
    # with a LONG immediate (6 bytes) instead of the architectural WORD immediate (4 bytes) -
    # the stray extra word executes as an illegal instruction (this was the draw_map_tile
    # crash at `btst #15,d0`).  Memory-EA immediates assemble correctly; only #n,dR is bad.
    # Emit the exact opcode words instead.
    code = re.sub(r'\b(btst|bchg|bclr|bset)(?:\.[bwl])?\s+#(\d+),d([0-7])\s*$',
                  lambda m: 'dc.w\t%d,%d' % (0x0800 + {'btst':0,'bchg':1,'bclr':2,'bset':3}[m.group(1)]*0x40
                                             + int(m.group(3)), int(m.group(2))),
                  code)
    # JAS BUG: MOVEP is mis-assembled, in two ways.  The 16-bit displacement word is never
    # emitted at all (`movep.l d0,64(a2)` assembles to the two opcode bytes alone), and in the
    # memory-to-register direction the two register numbers land in each other's fields
    # (`movep.l 0(a3),d4` came out as `movep.l 0(a4),d3`).  Nothing diagnoses it: the missing
    # word makes the NEXT instruction's first word read as the displacement, so the whole
    # stream after a movep decodes as something else.  blit_bitmap, draw_map_tile and the four
    # minimap draws are built on movep - it is how a chunky value is written across the ST's
    # four interleaved bitplanes - so this silently corrupted the entire renderer.
    #     0000 rrr 1 mm 001 aaa  +  d16     mm(8..6): 4=w mem->reg, 5=l mem->reg,
    #                                                 6=w reg->mem, 7=l reg->mem
    code = re.sub(r'\bmovep\.([wl])\s+d([0-7]),(-?\d+)\(a([0-7])\)\s*$',
                  lambda m: _movep(m.group(2), m.group(4), m.group(3),
                                   6 if m.group(1) == 'w' else 7), code)
    code = re.sub(r'\bmovep\.([wl])\s+(-?\d+)\(a([0-7])\),d([0-7])\s*$',
                  lambda m: _movep(m.group(4), m.group(3), m.group(2),
                                   4 if m.group(1) == 'w' else 5), code)
    if re.search(r'\bmovep\b', code):
        raise SystemExit("gnuas_to_jas: unhandled movep form (JAS assembles it wrong): %s"
                         % code.strip())
    code = underscore(code)
    for ours, theirs in ARCHIVE_ALIASES:          # see the table
        code = re.sub(r'(?<![\w.])%s(?![\w.])' % re.escape(ours), theirs, code)
    # module-prefix file-local labels (Lxxx) so concatenated units don't collide
    code = re.sub(r'(?<![\w.])(L\w+)', prefix + r'\1', code)
    return code

# The immediate-EA macros defined in src/asm/*.s (andib_ea/andiw_ea/cmpib_ea/cmpiw_ea - see the
# note there) exist because gas has no mnemonic for the AND/CMP-with-immediate-EA encodings the
# original uses.  JAS has no .macro, so expand them here to the exact opcode words.
_EA_MACROS = {}
for _nm, _base in (('or', 0x8000), ('sub', 0x9000), ('cmp', 0xb000),
                   ('and', 0xc000), ('add', 0xd000)):
    _EA_MACROS[_nm + 'ib_ea'] = _base + 0x003c      # <op>.b #imm,dN
    _EA_MACROS[_nm + 'iw_ea'] = _base + 0x007c      # <op>.w #imm,dN
# The long form takes a 32-bit immediate, which in power.s is an ADDRESS (map_col_ptrs).  It
# has to stay a symbol through to the object file so the linker can relocate it, so this one
# expands to an opcode word plus a dc.l of the operand rather than a pair of literal words.
_EA_MACROS_L = {}
for _nm, _base in (('or', 0x8000), ('sub', 0x9000), ('cmp', 0xb000),
                   ('and', 0xc000), ('add', 0xd000)):
    _EA_MACROS_L[_nm + 'il_ea'] = _base + 0x00bc    # <op>.l #imm,dN
# ffp.s spells the same three macros without the ANDI/CMPI/SUBI `i` (andl_ea / cmpw_ea /
# subw_ea).  They are the identical encodings, so alias them rather than leave ffp.s
# unexpandable: an unexpanded macro call reaches JAS as an unknown mnemonic and JAS dies
# without printing anything, so it would look like the emulator faulting, not a source error.
for _a, _b in (('andl_ea', 'andil_ea'), ('oril_ea', 'oril_ea'), ('addl_ea', 'addil_ea'),
               ('subl_ea', 'subil_ea'), ('cmpl_ea', 'cmpil_ea')):
    if _b in _EA_MACROS_L:
        _EA_MACROS_L[_a] = _EA_MACROS_L[_b]
for _a, _b in (('cmpw_ea', 'cmpiw_ea'), ('subw_ea', 'subiw_ea'), ('andw_ea', 'andiw_ea'),
               ('addw_ea', 'addiw_ea'), ('orw_ea', 'oriw_ea'),
               ('cmpb_ea', 'cmpib_ea'), ('subb_ea', 'subib_ea'), ('andb_ea', 'andib_ea'),
               ('addb_ea', 'addib_ea'), ('orb_ea', 'orib_ea')):
    _EA_MACROS[_a] = _EA_MACROS[_b]

def expand_ea_macros(lines):
    """drop the .macro/.endm definitions and expand each call to its dc.w opcode pair"""
    out, skip = [], False
    for l in lines:
        st = l.strip()
        if st.startswith('.macro'):
            skip = True
            continue
        if skip:
            if st.startswith('.endm'):
                skip = False
            continue
        m = re.match(r'\s*(\w+)\s+(0x[0-9a-fA-F]+|\d+)\s*,\s*(\d)\s*(\|.*)?$', l)
        if m and m.group(1) in _EA_MACROS:
            op = _EA_MACROS[m.group(1)] + int(m.group(3)) * 0x200
            imm = int(m.group(2), 0)
            out.append("\tdc.w\t%d,%d%s" % (op, imm, ("\t" + m.group(4)) if m.group(4) else ""))
            continue
        m = re.match(r'\s*(\w+)\s+([^,|]+?)\s*,\s*(\d)\s*(\|.*)?$', l)
        if m and m.group(1) in _EA_MACROS_L:
            op = _EA_MACROS_L[m.group(1)] + int(m.group(3)) * 0x200
            out.append("\tdc.w\t%d%s" % (op, ("\t" + m.group(4)) if m.group(4) else ""))
            out.append("\tdc.l\t%s" % m.group(2))
            continue
        out.append(l)
    return out

def expand_rept(lines):
    """expand GNU-as `.rept N` / `.endr` blocks (JAS/Alcyon has no such directive) by
    repeating the body N times, exactly as gas would before assembling."""
    out, i = [], 0
    while i < len(lines):
        m = re.match(r'\s*\.rept\s+(\d+)', lines[i])
        if m:
            n, body, i = int(m.group(1)), [], i + 1
            while i < len(lines) and not re.match(r'\s*\.endr\b', lines[i]):
                body.append(lines[i]); i += 1
            i += 1                              # skip the .endr
            out += body * n
        else:
            out.append(lines[i]); i += 1
    return out

# Routines to leave out of the combined unit entirely.  See main()'s --skip.
SKIP = set()
_RTN = re.compile(r"\|\s*----\s*(\w+)\s*@\s*0x[0-9a-fA-F]+\s*\(\d+\s*bytes\)\s*----")


def translate_file(path):
    prefix = "M%s_" % re.sub(r'\W', '', os.path.basename(path).split('.')[0])[:3]
    out = []
    skipping = False
    for l in expand_rept(expand_ea_macros([x.rstrip('\n') for x in open(path)])):
        if l.lstrip().startswith('|'):         # whole-line comment
            m = _RTN.search(l)
            if m:                              # routine header: starts a new routine
                skipping = m.group(1) in SKIP
            continue
        if skipping:
            continue
        t = translate_line(l, prefix)
        if t is not None:
            out.append(t)
    return out

# Storage an ASM object owns, rather than a routine: `| ==== bss @ ASM05 ====` opens a block
# of label/.space declarations that belong in that OBJECT's .bss section.  It has to be said
# explicitly, because a bss declaration has no address of its own for the span table to place
# it by - and because our src/asm split is not the object split (gfxio.s and render.s both feed
# ASM10).  Written in gas syntax (`.space N`) so recon/verify_asm.py can keep assembling these
# files with m68k-elf-as; `.space` becomes JAS's `.ds.b` here.  Sozobon LD lays every object's
# .bss section down first, in link order, and the commons after - which is why a global that
# sits in the shipped binary's FIRST 22246 BSS bytes has to come from a .bss section (an asm
# block here, or a C `static`) and not from a file-scope definition in data_bss.c.
BSSHDR = re.compile(r"[|;]\s*====\s*bss\s*@\s*(\w+)\s*====")
BSS_BLOCKS = {}

def translate_by_routine(path):
    """[(name, addr, [translated lines])] - the same translation translate_file does, but cut
    at the `| ---- name @ addr (n bytes) ----` headers so a routine can be emitted into
    whichever OBJECT the original put it in rather than into its source file's unit.  Lines
    before the first header (a module preamble) come back under name None."""
    prefix = "M%s_" % re.sub(r'\W', '', os.path.basename(path).split('.')[0])[:3]
    hdr = re.compile(r"[|;]\s*----\s*(\w+)\s*@\s*(0x[0-9a-fA-F]+)\s*\(\d+\s*bytes\)\s*----")
    out, cur = [], (None, None, [])
    bss = None
    for l in expand_rept(expand_ea_macros([x.rstrip('\n') for x in open(path)])):
        if l.lstrip().startswith('|'):
            m = hdr.search(l)
            if m:
                bss = None
                out.append(cur)
                cur = (m.group(1), int(m.group(2), 16), [])
                continue
            m = BSSHDR.search(l)
            if m:                                 # storage this object owns - see BSSHDR
                bss = m.group(1)
                BSS_BLOCKS.setdefault(bss, [])
            continue
        if bss is not None:
            t = translate_line(l, prefix)
            if t is not None:
                BSS_BLOCKS[bss].append(re.sub(r'\.space\s+(\d+)', r'.ds.b\t\1', t))
            continue
        t = translate_line(l, prefix)
        if t is not None:
            cur[2].append(t)
    out.append(cur)
    return [(n, a, b) for n, a, b in out if b]


def split_into_objects(spec_path, only=None):
    """{unit name: [lines]} - every hand-asm routine placed into the ORIGINAL's object.

    An object is one contiguous span of TEXT, so a routine belongs to whichever span contains
    its address.  Our src/asm files are not those objects: render.s alone spreads over five of
    them.  Anything that falls in no span (a routine the original took from a library member,
    which we keep only so the link resolves) goes to ASM99 so nothing is dropped silently.
    """
    spec = json.load(open(spec_path))
    spans = [(int(o["addr"], 16), int(o["addr"], 16) + o["size"], "ASM%02d" % o["n"])
             for o in spec["objects"]]
    bucket = collections.defaultdict(list)
    placed = collections.Counter()
    for p in sorted(glob.glob(os.path.join(ROOT, "src", "asm", "*.s"))):
        stem = os.path.splitext(os.path.basename(p))[0]
        if only is not None and stem not in only:
            continue                              # sound.s is supplied by gen_sound.py instead
        for name, addr, body in translate_by_routine(p):
            if name in SKIP:      # translate_by_routine cuts by header; honour --skip here too
                continue
            unit = "ASM99"
            if addr is not None:
                for lo, hi, u in spans:
                    if lo <= addr < hi:
                        unit = u
                        break
            bucket[unit].append((addr if addr is not None else 0, name, os.path.basename(p), body))
            placed[unit] += 1
    units = collections.OrderedDict()
    for _, _, n in list(spans) + [(0, 0, "ASM99")]:
        items = sorted(bucket.get(n, []))
        by_addr = {a: k for k, (a, _, _, _) in enumerate(items)}
        # An abs_branch target that the source has no label for: it is `<next routine> - 2`,
        # the preceding routine's final rts, so plant the label on that line.  Most of them the
        # source already names (connect.s labels its rts as L3e0c4, L3e1cc); only the one that
        # falls at the end of a routine with no label of its own needs this.
        txt = "\n".join(l for _, _, _, b in items for l in b)
        defined = set(re.findall(r'^(\w+):', txt, re.M))
        for ref in sorted(set(re.findall(r'(?<![\w.])(\w*L([0-9a-f]{4,6}))(?![\w.])', txt))):
            name, hx = ref
            if name in defined:
                continue
            k = by_addr.get(int(hx, 16) + 2)
            if k is None or k == 0:
                continue
            body = items[k - 1][3]
            if body and body[-1].strip().endswith("rts"):
                body.insert(len(body) - 1, "%s:" % name)
        # by ADDRESS, not by source file: the object's routines sit in the original's order,
        # which is what the layout has to reproduce.
        lines = ["\t.text"]
        for a, name, src, body in items:
            lines.append("; ---- %s @ 0x%x (%s) ----" % (name or "(preamble)", a, src))
            lines += body
        # The shared tails: a branch to an UNDEFINED symbol is not something JAS can emit a
        # displacement for - it dies without a diagnostic - so a unit that still reaches one
        # (an Ltail_ that found no routine to plant on, or a rect-block share) needs its own.
        body = "\n".join(lines)
        defined = {m.group(1) for m in re.finditer(r'^(\w+):', body, re.M)}
        for nm in sorted(set(re.findall(r'(?<![\w.])\w*L[0-9a-f]{4,6}(?![\w.])', body))):
            if not re.search(r'^%s:' % re.escape(nm), body, re.M):
                lines += ["; ---- return-tail target with nowhere to plant ----",
                          "%s:" % nm, "\trts"]
        body = "\n".join(lines)
        for nm, sh in list(SHIMS.items()) + list(GLUE.items()):
            if nm in defined:
                continue
            if re.search(r'(?<![\w.])%s(?![\w.])' % re.escape(nm), body):
                lines += ["; ---- shared tail, one copy per object ----", "%s:" % nm] + sh
        if BSS_BLOCKS.get(n):
            lines += ["; ---- storage this object owns (see BSSHDR) ----", "\t.bss"]
            lines += BSS_BLOCKS[n]
        units[n] = lines
    return units, placed


def exported_syms(path):
    """the .globl symbols a module exports (its entry points)."""
    return [m.group(1) for l in open(path)
            for m in [re.match(r'\s*\.globl\s+(\S+)', l)] if m]

def stub_lines(path):
    """cdecl-safe link stubs (`clr.w d0 / rts`) for a module we haven't ported yet, so the
    whole thing links into a full-size PRG.  The stubbed subsystem is INERT at runtime -
    a bring-up scaffold, not a working port (see docs/RUNNABLE-BUILD.md)."""
    out = ["; ==== %s (LINK STUBS - inert) ====" % os.path.basename(path)]
    for s in exported_syms(path):
        out += [".globl _%s" % s, "_%s:" % s, "\tclr.w\td0", "\trts"]
    return out

# Shared "tails" the byte-exact asm reached by absolute address into a neighbouring C function
# (not expressible as a relocatable symbol).  For the runnable build we provide equivalent
# local definitions in the combined unit.  STATUS: rng.s + mouse.s translate & assemble; geom
# via this shim; connect.s/render.s/sound.s still need per-module work (JAS crashes without a
# diagnostic on any unhandled construct, so each is a bisect-debug cycle).
#
# Each is emitted ONLY if the translated modules did not already define that label.
# geom.s used to be one such share; since it was rewritten to carry the whole rect
# block - rc_intersect, rect_equal and in_map_bounds around their common
# "clr.w d0 / rts" tail - it defines rc_intersect_ret0 itself, and emitting the shim
# too gave JAS a duplicate label.  JAS does not diagnose that: it runs off into the
# weeds and stemu reports a wild PC ("bad effective address mode 7 reg 7"), which
# looks like an emulator fault rather than a source error.  Hence the guard.
SHIMS = {
    "rc_intersect_ret0": ["\tclr.w\td0", "\trts"],   # rect block's shared 'return 0' (0x31a40)
    "asm_ret_shim":      ["\trts"],                  # bare return tail (connect.s `bcs <func>-2`)
}

# Line-A init (referenced by mouse.s): the 0xA000 opcode returns the line-A variable base.
# Must be asm - it is a raw Line-A instruction, not expressible in C.  (The Atari lowmem / ST
# hardware globals - nvbls, _vblqueue, conterm, vid_sync_mode - are absolute-address MACROS in
# simcity.h, not symbols here: JAS accepts `sym .equ value`, but Sozobon LD then truncates the
# output when an object exports absolute equ symbols, so the C-side macro is the way.)
# Emitted only if no translated module defines it - mouse.s now carries the real routine.
GLUE = {
    "_linea_init": ["\tdc.w\t40960",   # 0xA000  Line-A init: returns the line-A variable base
                    "\trts"],
}

def main():
    # args: [outpath] [--only mod1,..] [--stub-rest]
    #   --only       restricts real translation to those module basenames
    #   --skip       drops individual routines (by their `| ---- name @ ... ----` header)
    #   --stub-rest  emit inert link stubs for the *excluded* modules so the link closes
    argv = sys.argv[1:]
    only = None
    if "--only" in argv:
        i = argv.index("--only")
        only = set(argv[i+1].split(","))
        del argv[i:i+2]
    if "--skip" in argv:
        i = argv.index("--skip")
        SKIP.update(argv[i+1].split(","))
        del argv[i:i+2]
    if "--only" in argv:
        i = argv.index("--only")
        only = set(argv[i+1].split(","))
        del argv[i:i+2]
    if "--split" in argv:
        i = argv.index("--split")
        spec, outdir = argv[i+1], argv[i+2]
        del argv[i:i+3]
        if "--skip" in argv:
            j = argv.index("--skip"); SKIP.update(argv[j+1].split(",")); del argv[j:j+2]
        # Register every module's own .globl exports first, exactly as the single-unit path
        # does: underscore() only prefixes names it knows, so without this a new asm entry
        # point that has no counterpart in the Ghidra export (task_yield_l,
        # transp_minimap_draw) goes out unprefixed while the C side calls _transp_...
        for _p in sorted(glob.glob(os.path.join(ROOT, "src", "asm", "*.s"))):
            if only is None or os.path.splitext(os.path.basename(_p))[0] in only:
                for _s in exported_syms(_p):
                    GLOBALS.setdefault(_s, 0)
        units, placed = split_into_objects(spec, only)
        mp = None
        for name, lines in units.items():
            if len(lines) <= 1:
                continue
            open(os.path.join(outdir, name + ".S"), "w", newline="").write(
                "\r\n".join(lines) + "\r\n")
        sys.stderr.write("split into %d units: %s\n"
                         % (sum(1 for u in units.values() if len(u) > 1),
                            " ".join("%s:%d" % (k, v) for k, v in placed.items())))
        return
    stub_rest = "--stub-rest" in argv
    if stub_rest:
        argv.remove("--stub-rest")
    out = argv[0] if argv else None

    allfiles = sorted(glob.glob(os.path.join(ROOT, "src", "asm", "*.s")))
    files = allfiles if only is None else [p for p in allfiles
                                           if os.path.splitext(os.path.basename(p))[0] in only]
    # A module's own .globl exports must underscore like every C global.  Ghidra-known symbols
    # already do (they are in GLOBALS), but a NEW asm entry point that has no original-binary
    # counterpart (e.g. task_yield_l, added for the runnable build) is absent from the export -
    # register each module's exports so `underscore()` prefixes them to match the C references.
    for p in files:
        for s in exported_syms(p):
            GLOBALS.setdefault(s, 0)
    lines = ["\t.text"]
    for p in files:
        lines.append("; ==== %s ====" % os.path.basename(p))
        lines += translate_file(p)
    if stub_rest:
        for p in allfiles:
            if p not in files:
                lines += stub_lines(p)
    defined = {m.group(1) for m in
               (re.match(r'^(\w+):', l) for l in lines) if m}
    shims = [l for name, body in SHIMS.items() if name not in defined
             for l in ["%s:" % name] + body]
    if shims:
        lines += ["; ---- shims for absolute-address code shares ----"] + shims
    glue = [l for name, body in GLUE.items() if name not in defined
            for l in ["%s:" % name, ".globl %s" % name] + body]
    if glue:
        lines += ["; ---- glue for entry points no module defines ----"] + glue
    text = "\r\n".join(lines) + "\r\n"
    if out:
        open(out, "w", newline="").write(text)
        sys.stderr.write("wrote %s (%d lines from %d files: %s)\n" %
                         (out, len(lines), len(files), ",".join(os.path.basename(p) for p in files)))
    else:
        sys.stdout.write(text)

if __name__ == "__main__":
    main()
