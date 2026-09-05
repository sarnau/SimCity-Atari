# What is left to make the LINK byte-identical

`make prg` already reproduces SIMCITY.PRG exactly (sha256 24a21af6…88571d), but it is a
**placement**: build_image lays each object's bytes at the address the original has them, and
build_prg resolves the fixups. `make link` is the real thing — hcc, jas and Sozobon LD — and it
is not close, even though its size nearly is:

| | shipped | `make link` | |
|---|---|---|---|
| TEXT | 80,678 | 80,768 | +90, and only **4.7 % of bytes land in the right place** |
| DATA | 171,520 | 171,520 | exact size, **25 % in place** |
| BSS | 116,498 | 115,716 | −782 (no file bytes) |
| file | 257,576 | 257,786 | +210 |

Size is nearly solved. **Layout is not**, and that is the whole remaining job.

## 1. The hand-asm is one object; the original scatters it (the dominant blocker)

`ASMJAS.JO` is a single 12,328-byte unit at the end of LDFILE. In the original those routines
sit in **13 separate spans**, interleaved with the C objects:

```
0x30000..0x31cc2  libc.s     694 B     0x38910..0x38be2  power.s     722 B
0x31974..0x319e6  rng.s      114 B     0x39e7c..0x39ed4  sched.s      90 B
0x319e6..0x31a6c  geom.s     134 B     0x3dea8..0x3e5e2  connect.s  1850 B
0x31b16..0x31b3a  mem.s       36 B     0x40358..0x4086c  gfxio.s     914 B
0x31cc2..0x42582  render.s  4174 B     0x425ac..0x430be  sound.s    2834 B
0x430be..0x43122  mouse.s    100 B     0x43144..0x4380a  libgem.s    770 B
0x4386c..0x4394c  ffp.s      224 B
```

Everything after the first asm insertion point is shifted, which is why fixing the C object
order alone (below) moved TEXT from 4.6 % to 4.7 %.

Note that several spans are not contiguous — render.s reaches from 0x31cc2 to 0x42582, and
libgem.s's routines are interleaved with the AESFAST members. **Our module split is not the
original's object split**, so this is not simply "emit 13 objects"; the grouping has to be
rediscovered first. Splitting also costs LDFILE entries: 52 objects + 4 archives today,
against LD's measured caps (1000 symbols / 100 objects / 60 files).

## 2. Object order — known exactly, and currently alphabetical

Derived from the lowest original address each object supplies:

```
FRONTEND OBJTREE WINDOW FILEUTIL DIALOG BOOT SIM_INIT MAP_VIEW DISASTER TRAFFIC TERRAFOR
HISTORY EVALUATI OVERLAYS MAPSCAN ZONE_BUI BRIDGE SPECIAL_ SCHEDULE TASKSTAC FINANCE BUDGET_D
CITYFILE PROTECTI MENU EDIT_WIN WINDOW_E FORMAT BUILD VIEWBOX MESSAGES CITY_DIA MAP_WIND
GRAPHS SPRITES SPRITEDR SOUND
```

with the archive members falling between SOUND and the FFP objects. Worth ~3.5 points of DATA
on its own and a prerequisite for everything else. The data-only objects (DATA, DATA_ART,
DATA_BSS, TOOLART, EVAL, NOTICE, PROBLEMS, ZONES) are not in this list because they supply no
TEXT; their position has to come from where their DATA lands.

## 3. The +90 bytes of TEXT

* **+78** — libgem.s's `aes_call`/`aes_call2` duplicate aescomn.o. Inseparable as things
  stand: `fselex_tail` calls `aes_call2`, and `aes_call2` ends with a `lea -0x3a(%pc)`
  reaching back into `aes_call`.
* **+14** — `Physbase`, kept deliberately (a macro's 16-bit return truncated the screen base).
* **−2** — net across 11 routines where JAS picks a different branch or call encoding.

## 4. JAS encoding fidelity

JAS assembles an intra-unit `jsr sym` as a 4-byte PC-relative `bsr` where the original has a
6-byte absolute `jsr`, and picks short branches where our layout allows them. Splitting the
asm into separate objects (#1) fixes the `jsr` half for free — a cross-object call has to be
absolute long. `jsr sym.l` is NOT the fix: JAS emits an undefined-symbol relocation for a
symbol it has, and LD resolves undefined to 0 silently.

## 5. Falls out once the layout is right

BSS (−782, no file bytes) and the relocation chain, which build_prg copies today (5,350 bytes)
because our layout is a placement rather than a link. A correct link generates it.

## Order to attack

1. Recover the original's **object grouping** for the hand-asm (#1) — everything else is
   blocked behind it, and it also settles #4.
2. Emit LDFILE in the known order, including the data-only objects (#2).
3. Close the +78 duplication (#3).

Until #1 lands, the link's size can keep improving while its bytes stay ~5 % in place, so
**size is the wrong progress metric from here on** — measure bytes-in-place instead.
