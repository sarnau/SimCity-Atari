#!/usr/bin/env python3
"""compare_prologues.py <scratch dir> <pf dump> - list functions whose prologue
(frame size + movem mask) differs from the original's.

A bsr displacement or a wrong constant costs a couple of bytes; a missing
register variable changes every instruction that touches it.  So the prologue
is the fastest way to find the functions whose SHAPE is wrong: the original is
typically frameless with four to nine register variables, and a reconstruction
that declares plain locals gets a LINK frame and matches almost nothing.
The mask says how many registers of each kind; declaration order says which.
"""
import json,bisect,struct,glob,os,sys,re
sys.path.insert(0,"/Users/sarnau/GitHub/SimCity Atari/recon"); import mangle_syms
REPO="/Users/sarnau/GitHub/SimCity Atari"
SC=sys.argv[1]          # scratch dir holding hsc_v123/c and the pf_*.txt baseline
ADDR={f["name"]:int(f["addr"],16) for f in json.load(open(REPO+"/recon/ghidra_export.json"))["functions"]}
NM=json.load(open(REPO+"/recon/name_map.json")); MANGLE=mangle_syms.build_map()
sa=sorted(ADDR.values())
prg=open(REPO+"/simcity/SIMCITY.PRG","rb").read()
m,ts,ds,bs,ss=struct.unpack(">HIIII",prg[:18]); img=prg[0x1C:0x1C+ts+ds]
def prologue(b):
    """(frame size, movem mask) from the first bytes of a function"""
    i=0; frame=None; mask=0
    if len(b)>=4 and b[0]==0x4e and b[1]==0x56:
        frame=-struct.unpack(">h",b[2:4])[0]; i=4
    if len(b)>=i+4 and b[i]==0x48 and b[i+1]==0xe7:
        mask=struct.unpack(">H",b[i+2:i+4])[0]
    elif len(b)>=i+2 and b[i]==0x2f and (b[i+1]&0xf0)==0x00:
        r=b[i+1]&7                  # move.l Dn,-(sp) or move.l An,-(sp)
        mask=1<<(15-(r if (b[i+1]&0x08)==0 else r+8))
    return (frame, mask)
def names(mask):
    r=[]
    for k in range(16):
        if mask & (1<<(15-k)): r.append(("d%d"%k) if k<8 else ("a%d"%(k-8)))
    return ",".join(r) or "-"
low={l.split()[1]:float(l.split()[2]) for l in open(sys.argv[2]) if float(l.split()[2])<90}
rows=[]

def objfiles(d):
    """the compiled objects, whether 'd' is the scratch dir or the build dir"""
    for sub in ("hsc_v123/c", ""):
        fs = sorted(glob.glob(os.path.join(d, sub, "*.O")))
        if fs:
            return fs
    sys.exit("no .O files under %s - pass the scratch dir or the build dir" % d)
for p in objfiles(SC):
    b=open(p,"rb").read()
    if len(b)<28: continue
    m2,t2,d2,b2,s2=struct.unpack(">HIIII",b[:18])
    text=b[28:28+t2]; sym=b[28+t2+d2:28+t2+d2+s2]
    fs={}
    for i in range(0,len(sym)-13,14):
        e=sym[i:i+14]; typ,val=struct.unpack(">HI",e[8:14])
        if (typ&0x8000) and (typ&0x0200) and not (typ&0x0800) and val<t2:
            fs.setdefault(e[:8].rstrip(b"\0").decode("latin1"),val)
    for n,off in fs.items():
        for rn,orig in list(NM.items())+[(x,x) for x in ADDR]:
            if ('_'+MANGLE.get(rn,rn))[:8]==n and orig in low:
                a=ADDR[orig]; i=bisect.bisect_right(sa,a)
                ob=img[a-0x30000:(sa[i] if i<len(sa) else a+200)-0x30000]
                po,pu=prologue(ob),prologue(text[off:off+40])
                if po!=pu: rows.append((low[orig],orig,po,pu))
                break
rows.sort(key=lambda r: r[0])
print("%-26s %5s | %-22s | %s"%("function","score","ORIGINAL","OURS"))
for sc,n,po,pu in rows:
    print("%-26s %5.1f | link %-5s save %-10s | link %-5s save %s"%(
        n,sc,po[0],names(po[1]),pu[0],names(pu[1])))
print("\n%d of %d low functions have a different prologue"%(len(rows),len(low)))
