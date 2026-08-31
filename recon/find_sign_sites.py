#!/usr/bin/env python3
"""Find signedness mismatch sites: per mapped function, align the sequence of
signedness-sensitive opcodes (signed vs unsigned branches, asr/lsr, divs/divu,
muls/mulu, ext) between our .O and the original, and report differing sites
with context."""
import json, struct, glob, re, sys, subprocess, difflib
SC = '/private/tmp/claude-501/-Users-sarnau-GitHub-SimCity-Atari/78fc51c9-0ac3-487c-a91d-814ed5be9ba2/scratchpad/compiler_id'
REPO = "/Users/sarnau/GitHub/SimCity Atari"
sys.path.insert(0, REPO + "/recon")
import mangle_syms, bisect

ADDR = {f["name"]: int(f["addr"],16) for f in json.load(open(REPO+"/recon/ghidra_export.json"))["functions"]}
SORTED = sorted(ADDR.values())
def osize(a):
    i = bisect.bisect_right(SORTED, a)
    return SORTED[i]-a if i < len(SORTED) else 0
MMAP = mangle_syms.build_map()
REV = {}
for n in ADDR: REV.setdefault(('_'+MMAP.get(n,n))[:8], []).append(n)

SIGNED = {'bge','bgt','ble','blt'}; UNSIGNED = {'bcc','bcs','bhi','bls'}
PAIR = {'bge':'bcc','bgt':'bhi','ble':'bls','blt':'bcs'}
INTERESTING = re.compile(r'^(bge|bgt|ble|blt|bcc|bcs|bhi|bls|asr|lsr|divs|divu|muls|mulu)[swlb]? ')

# original instruction stream per address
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

def key_ops(stream):
    out = []
    for idx, t in enumerate(stream):
        m = INTERESTING.match(t)
        if m: out.append((m.group(1), idx))
    return out

report = []
for p in sorted(glob.glob(SC+'/hsc_build/c/*.O')):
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
        end = defs[k+1][0] if k+1 < len(defs) else len(text)
        cands = REV.get(nm, [])
        if len(cands) != 1: continue
        g = cands[0]; a = ADDR[g]
        osz = osize(a)
        open('/tmp/sf.bin','wb').write(text[off:end])
        out = subprocess.run(['m68k-elf-objdump','-D','-b','binary','-m','68000','/tmp/sf.bin'],
                             capture_output=True, text=True).stdout
        ours = [l.split('\t')[-1].rstrip() for l in out.splitlines() if re.match(r'^\s+[0-9a-f]+:', l)]
        orig = orig_stream(a, osz or (end-off))
        ko, kg = key_ops(ours), key_ops(orig)
        sm = difflib.SequenceMatcher(None, [x[0] for x in ko], [x[0] for x in kg])
        for tag, i1, i2, j1, j2 in sm.get_opcodes():
            if tag != 'replace': continue
            for x, y in zip(ko[i1:i2], kg[j1:j2]):
                o_op, g_op = x[0], y[0]
                sflip = (o_op in SIGNED and g_op in UNSIGNED) or (o_op in UNSIGNED and g_op in SIGNED) \
                        or {o_op,g_op} in ({'asr','lsr'}, {'divs','divu'}, {'muls','mulu'})
                if not sflip: continue
                ctx_o = ' ; '.join(ours[max(0,x[1]-2):x[1]+1])
                ctx_g = ' ; '.join(orig[max(0,y[1]-2):y[1]+1])
                report.append((p.split('/')[-1], g, o_op, g_op, ctx_o, ctx_g))
for r in report:
    print("%-12s %-26s ours=%-4s orig=%-4s\n    ours: %s\n    orig: %s" % r)
print(len(report), "sites")
