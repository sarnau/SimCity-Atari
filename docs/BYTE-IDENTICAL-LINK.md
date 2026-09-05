# What is left to make the LINK byte-identical

`make prg` already reproduces SIMCITY.PRG exactly (sha256 24a21af6…88571d), but it is a
**placement**: build_image lays each object's bytes at the address the original has them, and
build_prg resolves the fixups. `make link` is the real thing — hcc, jas and Sozobon LD — and it
is not close, even though its size nearly is:

| | shipped | `make link` | |
|---|---|---|---|
| TEXT | 80,678 | 81,236 | +558, **13.2 % of bytes land in the right place** (4.7 % before the split) |
| DATA | 171,520 | 171,520 | exact size, **25.1 % in place** |
| BSS | 116,498 | 115,716 | −782 (no file bytes) |
| file | 257,576 | 258,270 | +694 |

The asm now goes out as the original's thirteen objects and the whole link is emitted in the
original's order, which is what moved TEXT from 4.7 % to 13.2 %. Size went the other way (+90
to +558) and that is expected: a cross-object call has to be absolute long where a single unit
could use a 4-byte `bsr`, which is the *faithful* form, and each unit needs its own copy of the
shared `rts` tails. **Judge this by bytes-in-place, not by size.**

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

### The grouping, recovered

An object occupies one contiguous span of TEXT, so the original's objects are the maximal runs
of a single owner. Attributing every function to its C object (measure_hsc_match's forward
map), its archive member (the 25 verified byte-identical above) or the hand-asm (the `| ---- name
@ addr ----` headers) partitions TEXT into 75 runs, and the runs no C object and no member owns
are the asm objects. There are **13**, holding 90 routines and 11,892 bytes
(`recon/asm_objects.json`):

| | address | bytes | our modules | |
|---|---|---|---|---|
| ASM1 | 0x30000 | 300 | libc.s | `_start`, the four trap dispatchers, `chkstk`, `dlibs_version` |
| ASM2 | 0x31974 | 248 | rng.s + geom.s | the three RNGs, `rand_core`, `mix_rand_sim`, the rect helpers |
| ASM3 | 0x31a8a | 244 | libc.s + mem.s | `strncpy` `strupr` `strcat` `strlen` `strcpy` `memset` `memsetw` `memcpy` |
| ASM4 | 0x31cc2 | 1426 | render.s | `blit_bitmap` alone |
| ASM5 | 0x38910 | 722 | power.s | the power flood fill |
| ASM6 | 0x39e7c | 88 | sched.s | `task_yield` / `task_resume` |
| ASM7 | 0x3b86a | 328 | render.s | `draw_map_tile` + one more |
| ASM8 | 0x3dea8 | 1850 | connect.s | the whole connect subsystem |
| ASM9 | 0x3f94c | 1066 | render.s | the minimap draws + `icon8_map_draw` |
| ASM10 | 0x40358 | 1300 | gfxio.s + render.s | line draw, clipping, LZSS, buffile |
| ASM11 | 0x421ba | 968 | render.s | `blit_offscreen`, `masked_offscreen_blit` |
| ASM12 | 0x425ac | 2934 | sound.s + mouse.s | the whole sound driver, then Line-A mouse |
| ASM13 | 0x4323c | 418 | libgem.s | `fsel_exinput`, `aes_ctrl`, `gem_fsel_dialog`, `fsel_state` |

**Our module split is not the original's.** `render.s` alone is spread over five objects (ASM4,
7, 9, 10, 11), and four objects mix routines we keep in different files.

**Three of the thirteen are not hand-written code at all** - they are library members we are
substituting for, which is why they sit exactly where members sit:

* **ASM1** is dLibs' startup object (DSTART.O's role), ahead of the first C object.
* **ASM3** sits *between* `strrchr.o` and `lmath.o`, i.e. it is a DLIBS member - the original's
  build of the string/memory routines, which is why ours had to be transcribed by hand.
* **ASM13** sits *between* `aesform3.o` and `aesgraf2.o`, i.e. it is AESFAST's file-selector
  member. Our GEMFST13 copy has one, but a different build (156-byte `fsel_exinput` against the
  archive's 742).

So the emit order is fixed and known: ASM1, then the C objects and members in the order below,
with each ASMn dropped in at its address.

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

1. ~~Recover the object grouping, and emit the 13 objects in the original's order~~ — **done**.
   `gnuas_to_jas.py --split` cuts by address; link.sh assembles one object per span and writes
   LDFILE in the recovered sequence.
2. **The data-only objects.** DATA, DATA_BSS, TOOLART and OSBIND supply no TEXT, so the order
   above cannot place them, and they are still appended — which is why DATA did not move
   (25.12 % before and after). Their position has to come from where their DATA lands.
3. **crt0.** The first TEXT mismatch is at 0x30009, nine bytes into `_start`: ASM01 diverges
   immediately, so everything inside that object is shifted even though the object itself is in
   the right place. verify_asm says our libc.s `_start` is byte-exact, so this is JAS's
   translation, not the source.
2. Emit LDFILE in the known order, including the data-only objects (#2).
3. Close the +78 duplication (#3).

Until #1 lands, the link's size can keep improving while its bytes stay ~5 % in place, so
**size is the wrong progress metric from here on** — measure bytes-in-place instead.
