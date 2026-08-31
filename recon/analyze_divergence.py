#!/usr/bin/env python3
"""Deep-dive divergence analysis: align every mapped function's instruction
stream against the original and classify each difference."""
import json, struct, glob, re, sys, subprocess, bisect, difflib
from collections import Counter, defaultdict

SC = '/private/tmp/claude-501/-Users-sarnau-GitHub-SimCity-Atari/78fc51c9-0ac3-487c-a91d-814ed5be9ba2/scratchpad/compiler_id'
REPO = "/Users/sarnau/GitHub/SimCity Atari"
sys.path.insert(0, REPO + "/recon")
import mangle_syms

ADDR = {f["name"]: int(f["addr"],16) for f in json.load(open(REPO+"/recon/ghidra_export.json"))["functions"]}
NAME_MAP = json.load(open(REPO+"/recon/name_map.json"))
SORTED = sorted(ADDR.values())
def osize(a):
    i = bisect.bisect_right(SORTED, a)
    return SORTED[i]-a if i < len(SORTED) else 0
MMAP = mangle_syms.build_map()
REV = {}
for n in ADDR: REV.setdefault(('_'+MMAP.get(n,n))[:8], []).append(n)
for rn, en in NAME_MAP.items():
    if en in ADDR: REV.setdefault(('_'+MMAP.get(rn,rn))[:8], []).append(en)

# ---- original instruction stream ----
orig_ins = []
for l in open(SC+'/full.asm'):
    parts = l.split('\t')
    try: a = int(parts[0].strip().rstrip(':'),16)
    except (ValueError, IndexError): continue
    orig_ins.append((a, parts[-1].rstrip()))
orig_addr = [a for a,_ in orig_ins]
def orig_stream(a, size):
    i = bisect.bisect_left(orig_addr, a)
    j = bisect.bisect_left(orig_addr, a+size)
    return [t for _, t in orig_ins[i:j]]

BRANCH = re.compile(r'^(b(?:ra|sr|hi|ls|cc|cs|ne|eq|vc|vs|pl|mi|ge|lt|gt|le))[sw]? ')
def norm(ins):
    """(mnemonic_base, canon_operands, size_suffix)"""
    ins = ins.strip()
    m = re.match(r'(\S+)(?:\s+(.*))?$', ins)
    if not m: return (ins, '', '')
    mnem, ops = m.group(1), m.group(2) or ''
    b = BRANCH.match(ins)
    size = ''
    base = mnem
    if b:
        base = b.group(1)
        size = mnem[len(base):]
        ops = 'TGT'
    else:
        mm = re.match(r'([a-z]+?)([bwl])$', mnem)
        if mm and mm.group(1) in ('move','movea','moveq','movem','add','adda','addi','addq','sub','suba','subi','subq','cmp','cmpa','cmpi','and','andi','or','ori','eor','eori','tst','clr','neg','not','ext','lsl','lsr','asl','asr','rol','ror','mulu','muls','divu','divs','swap','lea','pea','link','unlk'):
            base, size = mm.group(1), mm.group(2)
    # canonicalize operands: absolute addresses -> ABS, immediates kept,
    ops = re.sub(r'0x[0-9a-f]{4,}', 'ABS', ops)
    ops = re.sub(r'%fp@\((-?\d+)\)', r'FP(\1)', ops)
    ops = re.sub(r'%sp@\((-?\d+)\)', r'SP(\1)', ops)
    return (base, ops, size)

def classify_pair(o, u):
    """same alignment slot, different instruction: classify"""
    ob, oo, os_ = norm(o)
    ub, uo, us = norm(u)
    # unrelocated references in OUR object (0x0 / tiny) vs real addresses:
    # reloc-equivalent noise, not codegen difference
    if ob == ub:
        zo = re.sub(r'0x[0-9a-f]+', 'A', uo); zg = re.sub(r'0x[0-9a-f]+', 'A', oo)
        if zo == zg and re.search(r'0x0\b|0x[0-9a-f]{1,3}\b', u) and re.search(r'0x[0-9a-f]{4,}', o):
            return 'reloc/address bytes only'
        ii_u = re.findall(r'#(\d+)', uo); ii_o = re.findall(r'#(\d+)', oo)
        if len(ii_u) == 1 and len(ii_o) == 1 and int(ii_u[0]) < 0x10000 <= int(ii_o[0]) and \
           re.sub(r'#\d+', '#I', uo) == re.sub(r'#\d+', '#I', oo):
            return 'reloc/address bytes only'
    if ob != ub:
        # mnemonic differs
        pair = (ub, ob)
        if {ob, ub} <= {'jsr','bsr'}: return 'call-kind (bsr vs jsr)'
        if {ob, ub} <= {'moveq','move'}: return 'moveq vs move'
        if {ob, ub} <= {'clr','move'}: return 'clr vs move #0'
        if {ob, ub} <= {'lea','adda','add','addq'}: return 'lea vs add (addr arith)'
        if {ob, ub} <= {'movea','move'}: return 'movea/move (reg class)'
        if ob in ('bge','bgt','ble','blt','bcc','bcs','bhi','bls','beq','bne') and \
           ub in ('bge','bgt','ble','blt','bcc','bcs','bhi','bls','beq','bne'):
            return 'branch condition differs'
        return 'different opcode (%s vs %s)' % (ub, ob)
    # same mnemonic
    if oo == uo and os_ != us: return 'size suffix only'
    # operand analysis
    oregs = re.findall(r'%([da][0-7])', o)
    uregs = re.findall(r'%([da][0-7])', u)
    ofp, ufp = 'FP(' in oo or 'fp@' in o, 'FP(' in uo or 'fp@' in u
    if oo != uo:
        canon_o = re.sub(r'%[da][0-7]', 'R', oo)
        canon_u = re.sub(r'%[da][0-7]', 'R', uo)
        if canon_o == canon_u:
            return 'register number only'
        if ofp and not ufp and uregs: return 'orig frame slot, ours register'
        if ufp and not ofp and oregs: return 'ours frame slot, orig register'
        oi = re.findall(r'#(-?\d+)', oo); ui = re.findall(r'#(-?\d+)', uo)
        if oi != ui and re.sub(r'#-?\d+','#I',canon_o)==re.sub(r'#-?\d+','#I',canon_u):
            return 'immediate value differs'
        cfo = re.sub(r'FP\(-?\d+\)', 'FP', canon_o); cfu = re.sub(r'FP\(-?\d+\)', 'FP', canon_u)
        if cfo == cfu and canon_o != canon_u:
            return 'frame offset differs (layout shift)'
        if ('ABS' in canon_o) != ('ABS' in canon_u):
            if 'FP' in (canon_u if 'ABS' in canon_o else canon_o):
                return 'global vs frame local'
            if uregs or oregs:
                return 'global vs register'
            return 'global vs other'
        cso = re.sub(r'SP\(-?\d+\)', 'SP', canon_o); csu = re.sub(r'SP\(-?\d+\)', 'SP', canon_u)
        if cso == csu and canon_o != canon_u:
            return 'sp offset differs'
        return 'operand shape differs'
    return 'identical-after-norm'

hunks = Counter()          # category -> instruction count
extra_ours = Counter(); extra_orig = Counter()
func_cat = defaultdict(Counter)
examples = defaultdict(list)
sizes = Counter()
nfuncs = 0

for p in sorted(glob.glob(SC+'/hsc_v123/c/*.O')):
    if p.split('/')[-1].startswith('DATA'): continue
    b = open(p,'rb').read()
    m2,t2,d2,b2,s2 = struct.unpack(">HIIII", b[:18])
    text = b[28:28+t2]
    sym = b[28+t2+d2:28+t2+d2+s2]
    defs = []
    for i in range(0,len(sym)-13,14):
        e = sym[i:i+14]
        typ,val = struct.unpack(">HI", e[8:14])
        if (typ&0x8000) and (typ&0x0200) and not (typ&0x0800) and val < t2:
            defs.append((val, e[:8].rstrip(b"\0").decode()))
    defs.sort()
    for k,(off,nm) in enumerate(defs):
        end = defs[k+1][0] if k+1 < len(defs) else t2
        cands = REV.get(nm, [])
        if len(cands) != 1: continue
        g = cands[0]; a = ADDR[g]
        osz = osize(a)
        if not osz or not (0.4 <= (end-off)/osz <= 2.5): continue
        nfuncs += 1
        open('/tmp/dd.bin','wb').write(text[off:end])
        out = subprocess.run(['m68k-elf-objdump','-D','-b','binary','-m','68000','/tmp/dd.bin'],
                             capture_output=True, text=True).stdout
        ours = [l.split('\t')[-1].rstrip() for l in out.splitlines() if re.match(r'^\s+[0-9a-f]+:', l)]
        orig = orig_stream(a, osz)
        No = [norm(x)[0] for x in ours]
        Ng = [norm(x)[0] for x in orig]
        sm = difflib.SequenceMatcher(None, No, Ng, autojunk=False)
        for tag, i1, i2, j1, j2 in sm.get_opcodes():
            if tag == 'equal':
                for x, y in zip(ours[i1:i2], orig[j1:j2]):
                    if x == y: continue
                    # same mnemonic, compare operands after masking ABS
                    c = classify_pair(y, x)
                    if c == 'identical-after-norm':
                        hunks['reloc/address bytes only'] += 1
                    else:
                        hunks[c] += 1; func_cat[g][c] += 1
                        if len(examples[c]) < 4: examples[c].append((g, x, y))
            elif tag == 'replace':
                n = max(i2-i1, j2-j1)
                if min(i2-i1, j2-j1) >= 1 and n <= 3:
                    for x, y in zip(ours[i1:i2], orig[j1:j2]):
                        c = classify_pair(y, x)
                        hunks[c] += 1; func_cat[g][c] += 1
                        if len(examples[c]) < 4: examples[c].append((g, x, y))
                    d = (i2-i1) - (j2-j1)
                    if d > 0: hunks['ours extra instructions'] += d; func_cat[g]['ours extra instructions'] += d
                    if d < 0: hunks['orig extra instructions'] += -d; func_cat[g]['orig extra instructions'] += -d
                else:
                    hunks['structural divergence (long replace)'] += n
                    func_cat[g]['structural divergence (long replace)'] += n
                    if len(examples['structural divergence (long replace)']) < 6:
                        examples['structural divergence (long replace)'].append(
                            (g, ' ; '.join(ours[i1:i1+3]) + ' ...', ' ; '.join(orig[j1:j1+3]) + ' ...'))
            elif tag == 'delete':
                hunks['ours extra instructions'] += i2-i1
                func_cat[g]['ours extra instructions'] += i2-i1
                for x in ours[i1:i2]:
                    extra_ours[norm(x)[0]] += 1
                    if len(examples['ours extra instructions']) < 6:
                        examples['ours extra instructions'].append((g, x, '(absent)'))
            elif tag == 'insert':
                hunks['orig extra instructions'] += j2-j1
                func_cat[g]['orig extra instructions'] += j2-j1
                for y in orig[j1:j2]:
                    extra_orig[norm(y)[0]] += 1
                    if len(examples['orig extra instructions']) < 6:
                        examples['orig extra instructions'].append((g, '(absent)', y))

print("functions analyzed:", nfuncs)
print("\n=== divergence categories (instruction slots) ===")
for c, n in hunks.most_common():
    print("%6d  %s" % (n, c))
print("\n=== ours-extra by mnemonic ==="); print(extra_ours.most_common(12))
print("=== orig-extra by mnemonic ==="); print(extra_orig.most_common(12))
print("\n=== examples ===")
for c, exs in examples.items():
    print("\n-- %s" % c)
    for g, x, y in exs:
        print("   %-24s ours: %-38s orig: %s" % (g[:24], x[:38], y[:60]))
print("\n=== functions dominated by each category (top offender per category) ===")
domin = Counter()
for g, cc in func_cat.items():
    domin[cc.most_common(1)[0][0]] += 1
for c, n in domin.most_common():
    worst = sorted(((cc[c], g) for g, cc in func_cat.items() if cc.most_common(1)[0][0]==c), reverse=True)[:3]
    print("%4d fns  %-40s e.g. %s" % (n, c, ", ".join("%s(%d)" % (g,v) for v,g in worst)))
