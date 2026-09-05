#!/usr/bin/env python3
"""lib_members.py [linkdir] - which archive member does each C module drag in, and is
that member's code in SIMCITY.PRG at all?

`make link` pulls 25 members out of DLIBS.A / LIBM.A / AESFAST.A / VDIFAST.A, and the
link map only says how big each one is.  Subtracting sizes to work out which of them the
shipped binary does *not* contain gives a different answer every time it is tried, because
our tree supplies some of the same library code twice - once as hand-asm in src/asm (so
build_prg can lay the bytes down) and once from the archive itself.

This settles it two ways that do not rely on subtraction:

  1. Link every C object ON ITS OWN against the four archives.  LD pulls a member only for
     a symbol that object leaves undefined, so the map from that link names the member's
     callers exactly.  (LD prints its map even with the rest of the program undefined.)
  2. Slide each pulled member's text over the whole original TEXT with its own relocation
     table as a don't-care mask.  A member that matches somewhere IS in the shipped binary,
     at that address, and its bytes are not excess.

Needs tools/stemu (for LD) and a drive built by tools/stemu/link.sh.
"""
import collections, glob, os, re, struct, subprocess, sys

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(REPO, "recon"))
import extract_lib as E

LINKDIR = sys.argv[1] if len(sys.argv) > 1 else os.path.join(REPO, "build", "link", "c")
WORK = os.path.join(REPO, "build", "libmap")
STEMU = os.path.join(REPO, "tools", "stemu", "stemu")
LIBS = [r"C:\SOZOBON\LIB\DLIBS.A", r"C:\SOZOBON\LIB\LIBM.A",
        r"C:\SOZOBON\LIB\AESFAST.A", r"C:\SOZOBON\LIB\VDIFAST.A"]
ARCHIVES = [os.path.join(REPO, "tools", "sozobon", d, a) for d, a in
            [("LIB", "DLIBS.A"), ("LIB", "LIBM.A"),
             ("GEMFST13", "AESFAST.A"), ("GEMFST13", "VDIFAST.A")]]


def relocated_text():
    """SIMCITY.PRG's TEXT with the GEMDOS fixup chain applied (delta = 0x30000)."""
    prg = open(os.path.join(REPO, "simcity", "SIMCITY.PRG"), "rb").read()
    _, ts, ds, bs, ss = struct.unpack(">HIIII", prg[:18])
    img = bytearray(prg[0x1C:0x1C + ts + ds])
    r = 0x1C + ts + ds + ss
    first = struct.unpack(">I", prg[r:r + 4])[0]
    r += 4
    if first:
        off = first
        img[off:off + 4] = struct.pack(">I", struct.unpack(">I", img[off:off + 4])[0] + 0x30000)
        while r < len(prg):
            b = prg[r]; r += 1
            if b == 0: break
            if b == 1: off += 254; continue
            off += b
            img[off:off + 4] = struct.pack(">I", struct.unpack(">I", img[off:off + 4])[0] + 0x30000)
    return bytes(img), ts


def member_mask(obj):
    """(text, mask, size) - mask marks the bytes the linker fills in, which must not be compared."""
    _, t2, d2, _, s2 = struct.unpack(">HIIII", obj[:18])
    rel = obj[28 + t2 + d2 + s2:28 + t2 + d2 + s2 + t2]
    mask = bytearray(t2)
    i = 0
    while i < len(rel) // 2:
        kind = struct.unpack(">H", rel[2 * i:2 * i + 2])[0] & 7
        if kind == 5:                              # longword: this word and the next
            mask[2 * i:2 * i + 4] = b"\x01" * 4
            i += 2
            continue
        if kind in (1, 2, 3, 4, 6):
            mask[2 * i:2 * i + 2] = b"\x01\x01"
        i += 1
    return obj[28:28 + t2], bytes(mask), t2


def isolated_links():
    """{member: {module, ...}}, {member: text size} from one LD run per C object."""
    drive = os.path.join(WORK, "c")
    subprocess.run(["rm", "-rf", WORK], check=True)
    os.makedirs(drive)
    for p in glob.glob(os.path.join(LINKDIR, "*.O")) + glob.glob(os.path.join(LINKDIR, "*.JO")):
        subprocess.run(["cp", p, drive], check=True)
    os.makedirs(os.path.join(drive, "SOZOBON"))
    subprocess.run(["cp", os.path.join(LINKDIR, "MAKE.TTP"), drive], check=True)
    for sub in ("BIN", "LIB"):
        subprocess.run(["cp", "-R", os.path.join(LINKDIR, "SOZOBON", sub),
                        os.path.join(drive, "SOZOBON", sub)], check=True)
    mods = sorted(os.path.basename(p) for p in glob.glob(os.path.join(drive, "*.O")))
    lines = [r"B = C:\SOZOBON\BIN", r"L = C:\SOZOBON\LIB", "", "link :"]
    for i, m in enumerate(mods):
        rf = "LDF%02d" % i
        open(os.path.join(drive, rf), "w", newline="").write("\r\n".join([m] + LIBS) + "\r\n")
        lines += ["\t$B\\ECHO.TTP ===%s" % m, "\t-$B\\LD.TTP -b -m -o ISO.PRG -f %s" % rf]
    open(os.path.join(drive, "MAKEFILE"), "w").write("\n".join(lines) + "\n")
    out = subprocess.run([STEMU, "-d", drive, r"C:\MAKE.TTP"],
                         capture_output=True, text=True, errors="replace").stdout
    pull, size, cur = collections.defaultdict(set), {}, None
    for ln in out.splitlines():
        m = re.match(r"^===(\S+)", ln.strip())
        if m:
            cur = m.group(1)[:-2]
            continue
        m = re.match(r"^C:\\SOZOB\((\S+?)\)\s+T ([0-9a-f]+)", ln.strip())
        if m and cur:
            pull[m.group(1)].add(cur)
            size[m.group(1)] = int(m.group(2), 16)
    return pull, size


def main():
    if not os.path.exists(os.path.join(LINKDIR, "SOZOBON", "BIN", "LD.TTP")):
        sys.exit("no link drive at %s - run `make link` first" % LINKDIR)
    pull, size = isolated_links()
    img, ts = relocated_text()
    where, near = {}, {}
    for arch in ARCHIVES:
        for name, body in E.members(arch):
            if name not in pull:
                continue
            text, mask, T = member_mask(body)
            hits = [0x30000 + a for a in range(0, ts - T + 1, 2)
                    if all(mask[i] or img[a + i] == text[i] for i in range(T))]
            where[name] = hits
            if not hits:
                # LIBM.A is a slightly different build of the float library from the one the
                # game was linked with (fp_ultof / fp_ftoi / fp_ftoul differ by 4 bytes in
                # total), so record the closest fit rather than calling the member absent.
                best = min(range(0, ts - T + 1, 2),
                           key=lambda a: sum(1 for i in range(T)
                                             if not mask[i] and img[a + i] != text[i]))
                near[name] = (0x30000 + best,
                              sum(1 for i in range(T)
                                  if not mask[i] and img[best + i] != text[i]))
    print("%-12s %5s  %-24s %s" % ("member", "text", "in SIMCITY.PRG at", "pulled in by"))
    total = insitu = 0
    for mem in sorted(pull, key=lambda k: (-size[k], k)):
        hits = where.get(mem, [])
        total += size[mem]
        insitu += size[mem] if hits else 0
        print("%-12s %5d  %-24s %s"
              % (mem, size[mem],
                 " ".join("0x%05x" % h for h in hits) or
                 ("0x%05x (%d bytes differ)" % near[mem] if mem in near else "NOT FOUND"),
                 " ".join(sorted(pull[mem]))))
    print("\n%d members, %d bytes of TEXT; %d bytes match the shipped binary in place."
          % (len(pull), total, insitu))
    odd = [m for m in pull if len(where.get(m, [])) != 1 and m not in near]
    if odd:
        print("members without exactly one match: %s" % " ".join(sorted(odd)))
    if near:
        print("closest-fit only (a different build of the same library): %s"
              % " ".join(sorted(near)))


if __name__ == "__main__":
    main()
