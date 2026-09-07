#!/usr/bin/env python3
"""Which OS calls a Sozobon/HSC .TTP makes - the scan behind docs/sozobon-oscalls.md.

    python3 recon/oscalls.py tools/hsc/*.TTP tools/sozobon/BIN/*.TTP

Every trap instruction in these binaries lives in the dLibs crt0, in one of four dispatchers
whose first stack argument is the function number.  So the surface is found by locating those
dispatchers and reading the `move.w #fn,-(sp)` (or `clr.w -(sp)`) immediately before each
`jsr <dispatcher>.l`.

The dispatchers are identified from their CALL SITES rather than by hunting traps, and are
required to begin by popping the return address to a static - `movel %sp@+,<abs>`, or
`movel %sp@,<abs>` for the AES/VDI one.  Both halves matter: the crt0's own inline Pterm sits
a few bytes before the gemdos dispatcher and traps too, so a scan that only asks "is there a
trap just after this address" reports it as a fifth entry point and attributes calls to it."""
import struct, sys, os, collections
TRAPS = {0x4E41: "GEMDOS", 0x4E42: "AES/VDI", 0x4E4D: "BIOS", 0x4E4E: "XBIOS"}
GEMDOS_NAMES = {0:"Pterm0",1:"Cconin",2:"Cconout",9:"Cconws",10:"Cconrs",11:"Cconis",7:"Crawcin",
  0x0e:"Dsetdrv",0x19:"Dgetdrv",0x1a:"Fsetdta",0x2f:"Fgetdta",0x3b:"Dsetpath",0x3c:"Fcreate",
  0x3d:"Fopen",0x3e:"Fclose",0x3f:"Fread",0x40:"Fwrite",0x41:"Fdelete",0x42:"Fseek",
  0x43:"Fattrib",0x47:"Dgetpath",0x48:"Malloc",0x49:"Mfree",0x4a:"Mshrink",0x4b:"Pexec",
  0x4c:"Pterm",0x4e:"Fsfirst",0x4f:"Fsnext",0x56:"Frename",0x57:"Fdatime",0x2a:"Tgetdate",0x2c:"Tgettime",0xff:"Pdomain"}
BIOS_NAMES = {1:"Bconstat",2:"Bconin",3:"Bconout",5:"Setexc",7:"Getbpb",11:"Kbshift"}
XBIOS_NAMES = {2:"Physbase",4:"Getrez",5:"Setscreen",7:"Setcolor",23:"Gettime",
               38:"Supexec"}
NAMES = {"GEMDOS": GEMDOS_NAMES, "BIOS": BIOS_NAMES, "XBIOS": XBIOS_NAMES, "AES/VDI": {}}

def scan(path, crt0_limit=0x200):
    b = open(path, "rb").read()
    m, t, d, bs, sym = struct.unpack(">HIIII", b[:18])
    if m != 0x601a: return None
    tx = b[28:28+t]
    # A dispatcher is a crt0 routine that a `move.w #fn,-(sp)` + `jsr abs.l` calls and whose
    # first instruction word within the next 0x20 bytes is a trap.  Finding them from the CALL
    # SITES rather than by walking back from each trap is what makes this work on both crt0s:
    # the inline Mshrink/Pterm traps in the startup path are not routines and have no callers.
    def trap_after(off):
        for k in range(off, min(off + 0x20, len(tx) - 1), 2):
            w = struct.unpack(">H", tx[k:k+2])[0]
            if w in TRAPS: return TRAPS[w]
        return None
    disp = {}
    for i in range(0, len(tx) - 5, 2):
        if struct.unpack(">H", tx[i:i+2])[0] != 0x4EB9: continue
        tgt = struct.unpack(">I", tx[i+2:i+6])[0]
        if tgt >= crt0_limit or tgt in disp or tgt % 2: continue
        # A dispatcher BEGINS by popping its return address to a static (`movel %sp@+,<abs>`,
        # or `movel %sp@,<abs>` for the AES/VDI one).  Requiring that excludes the crt0's own
        # inline Pterm/Mshrink trap, which sits a few bytes earlier and otherwise looks the same
        # to a scan that only asks "is there a trap just after this address".
        head = struct.unpack(">H", tx[tgt:tgt+2])[0]
        if head not in (0x23DF, 0x23D7): continue
        api = trap_after(tgt)
        if api: disp[tgt] = api
    calls = collections.defaultdict(collections.Counter)
    i = 0
    while i < len(tx) - 9:
        w = struct.unpack(">H", tx[i:i+2])[0]
        fn, nxt = None, None
        if w == 0x3F3C: fn, nxt = struct.unpack(">H", tx[i+2:i+4])[0], i + 4
        elif w == 0x4267: fn, nxt = 0, i + 2
        if fn is not None and struct.unpack(">H", tx[nxt:nxt+2])[0] == 0x4EB9:
            tgt = struct.unpack(">I", tx[nxt+2:nxt+6])[0]
            if tgt in disp: calls[disp[tgt]][fn] += 1
            i = nxt + 6; continue
        i += 2
    return disp, calls, t

if __name__ == "__main__":
    per = collections.defaultdict(lambda: collections.defaultdict(collections.Counter))
    for p in sys.argv[1:]:
        r = scan(p)
        if not r: continue
        disp, calls, n = r
        base = os.path.basename(p)
        print("%-12s text %6d  dispatchers: %s" % (base, n,
              " ".join("%s@0x%03x" % (k, o) for o, k in sorted(disp.items()))))
        for api in sorted(calls):
            names = NAMES[api]
            print("   %-8s %s" % (api, ", ".join("%s(%d)" % (names.get(f, "#%d" % f), c)
                  for f, c in sorted(calls[api].items()))))
            for f, c in calls[api].items(): per[api][f][base] += c
    if len(sys.argv) > 2:
        print("\n== union ==")
        for api in sorted(per):
            for f in sorted(per[api]):
                who = sorted(per[api][f])
                print("  %-8s %-10s %3d sites  %s" % (api, NAMES[api].get(f, "#%d" % f),
                      sum(per[api][f].values()), " ".join(w.replace(".TTP", "") for w in who)))
