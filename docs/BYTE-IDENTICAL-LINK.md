# The LINK is byte-identical

`make prg` reproduces SIMCITY.PRG by **placement**: build_image lays each object's bytes at the
address the original has them and build_prg resolves the fixups. `make link` is the real
thing — hcc, top123, jas and Sozobon LD — and this file is the record of what it took to make
that produce the same file. It is written oldest-finding-first; the order at the bottom is the
order the work went in.

**`make link` reproduces SIMCITY.PRG byte for byte** — sha256 `24a21af6…88571d`, the same
257,576 bytes, out of hcc, top123, jas and Sozobon LD. `make prg`, the placement, still does
too; the two paths agree.

| | shipped | `make link` | |
|---|---|---|---|
| TEXT | 80,678 | 80,678 | every byte identical |
| DATA | 171,520 | 171,520 | every byte identical |
| BSS | 116,498 | 116,498 | exact, every object at its original address |
| reloc | 5,350 | 5,350 | every entry identical |
| file | 257,576 | 257,576 | **identical** |

One byte of that is not the toolchain's. Sozobon LD ends the relocation chain with a zero, and
so does every Sozobon-linked binary in `tools/` — all seventeen of them. SIMCITY.PRG does not:
its chain ends on a delta, which GEMDOS accepts because the loader stops at a zero *or* at end
of file. So the shipped executable was trimmed by one byte after linking, and `link.sh`
reproduces that trim as an explicit post-link step (guarded: a single trailing `00`, and only
when there is a chain to terminate). It is not something LD does, and the script says so.

The asm goes out as the original's own objects — thirteen of hand-written assembly plus one
standing in for a library member — every one of the 25 archive members the link pulls is
extracted and listed at its own address, and the whole link is emitted in the original's
sequence. **Judge this by bytes-in-place, not by size**: size was within 0.3 % while only
4.7 % of the bytes were in the right place.

## What it came down to

Five rules, none of them guessable, each of which cost days to find. They are the reusable part
of this document; the rest is how they were found.

* **An object is one contiguous run of TEXT.** So the original's objects are the maximal runs of
  a single owner, and attributing every function to its C module, its archive member or the
  hand-asm partitions the segment and *recovers the link order*. Everything else followed from
  having that.
* **Sozobon LD lays every object's `.bss` section down first, in link order, then the commons.**
  The shipped BSS is in two halves and the boundary is visible — the last `.bss` section is
  aescomn.o's AES block, ending at `0x7300c`.
* **A common is allocated where it is FIRST MENTIONED**, walking objects in link order; within
  an object the emission order is initialised data, functions, that module's own commons, then
  everything it references. So a global must be *defined in the module that owns it*: a
  catch-all data module puts it wherever its first referrer happens to be.
* **The compiler is the hypothesis.** A 7 % byte-match was read for months as "the C is not a
  matching decompilation". It was the wrong compiler (HSC's `hcc` v121 + `top` v123, not the
  stock Sozobon beside it) and missing `register` declarations. See the assessment in
  docs/RUNNABLE-BUILD.md.
* **Measure bytes-in-place, with the relocated fields masked.** Size agrees long before the
  layout does, and an unmasked comparison hides a correct function behind one wrong address.

# The problem, as it stood

Everything from here down is the diagnosis and the work, in the order it happened — kept because
the reasoning is the useful part, and because two of the conclusions in it were wrong in
instructive ways. Nothing below describes the build as it is now.

## 1. The hand-asm was one object; the original scatters it (the dominant blocker)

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
rediscovered first. Splitting also costs LDFILE entries — 52 objects + 4 archives when this was
written, against LD's measured caps (1000 symbols / 100 objects / 60 files); the finished link
uses all 60 file slots, which is where this pressure ended up.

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
substituting for, which is why they sit exactly where members sit (step 9 later added a fourth,
ASM14 for LIBM's `fpconv.o`, so `recon/asm_objects.json` holds 14 today):

* **ASM1** is dLibs' startup object (DSTART.O's role), ahead of the first C object.
* **ASM3** sits *between* `strrchr.o` and `lmath.o`, i.e. it is a DLIBS member - the original's
  build of the string/memory routines, which is why ours had to be transcribed by hand.
* **ASM13** sits *between* `aesform3.o` and `aesgraf2.o`, i.e. it is AESFAST's file-selector
  member. Our GEMFST13 copy has one, but a different build (156-byte `fsel_exinput` against the
  archive's 742).

So the emit order is fixed and known: ASM1, then the C objects and members in the order below,
with each ASMn dropped in at its address.

## 2. Object order — known exactly, and at the time alphabetical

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

## 3. The +90 bytes of TEXT (all since gone)

* **+78** — libgem.s's `aes_call`/`aes_call2` duplicate aescomn.o. Read as inseparable at the
  time: `fselex_tail` calls `aes_call2`, and `aes_call2` ends with a `lea -0x3a(%pc)` reaching
  back into `aes_call`. They separated the moment aescomn.o was placed at its own address and
  the references were redirected to the member's spelling (step 6).
* **+14** — `Physbase`, kept deliberately (a macro's 16-bit return truncated the screen base).
* **−2** — net across 11 routines where JAS picks a different branch or call encoding.

## 4. JAS encoding fidelity

JAS assembles an intra-unit `jsr sym` as a 4-byte PC-relative `bsr` where the original has a
6-byte absolute `jsr`, and picks short branches where our layout allows them. Splitting the
asm into separate objects (#1) fixes the `jsr` half for free — a cross-object call has to be
absolute long. `jsr sym.l` is NOT the fix: JAS emits an undefined-symbol relocation for a
symbol it has, and LD resolves undefined to 0 silently.

## 5. What would fall out once the layout was right

BSS (−782, no file bytes) and the relocation chain, which build_prg copies today (5,350 bytes)
because our layout is a placement rather than a link. A correct link generates it.

## Order to attack

1. ~~Recover the object grouping, and emit the 13 objects in the original's order~~ — **done**.
   `gnuas_to_jas.py --split` cuts by address; link.sh assembles one object per span and writes
   LDFILE in the recovered sequence.
2. ~~The data-only objects~~ — **three of the four placed.** They supply no TEXT, so the
   address order cannot reach them, but build_prg can: it slides each object's DATA over the
   original reloc-masked. TOOLART's 12,578 bytes land at +0x16172, between MENU (+0x159f6) and
   EDIT_WIN (+0x19294), and it is in the sequence there now (DATA 25.12 % → 26.00 %).
   DATA_BSS contributes only commons and OSBIND only `Physbase`, which the original has no
   counterpart for, so both go last where they shift nothing.

   **DATA.O cannot be placed, and that is a structural finding.** Its 2,358 bytes match nothing
   contiguous in the original, because `data.c` is a catch-all our re-split created: its 17
   globals run from DATA+0x00000 to +0x1c0c2, with an 82,500-byte gap in the middle. The 26
   objects that place exactly cover 169,162 of the 171,520 bytes, and the **seven gaps between
   them total exactly DATA.O's 2,358 bytes**:

   | gap | bytes | what is in it |
   |---|---|---|
   | +0x00000 | 62 | `msg_no_memory`, `msg_stack_overflow`, `errno`, `argc`, `argv` — dLibs crt0's own data |
   | +0x1427e | 68 | `blit_edge_mask_left`, `edge_mask_right_blit` — blit_bitmap's masks |
   | +0x14430 | 10 | no `data.c` global |
   | +0x145a4 | 18 | `gfloat_ext_market`, `g_sim_rng` |
   | +0x159fa | 1912 | `tile_anim_next` |
   | +0x1b534 | 160 | `minimap_overlay_masks`, `cover_glyphs_min` |
   | +0x1c0c2 | 128 | `line_color_planes` |

   **Split, and DATA went from 26.0 % to 99.44 % in place.** Five of the seven are their own
   source files - `crt0data.c`, `blitmask.c`, `tileanim.c`, `minimask.c`, `linecol.c`. The
   other two are at the head of the module whose DATA follows them (`g_mapgen_rng` in
   terraform.c, `g_sim_rng` and `gfloat_ext_market` in zone_build.c), which is byte-neutral -
   an object boundary emits nothing, and each one's data ends exactly where the next module's
   begins - and it was forced: **Sozobon LD's file table is sixty entries** (`cmpi.w #60` in
   LD.TTP, beside the 100-object and 200-skip siblings) and seven new objects put us two over.
   Two more entries came from dropping `osbind.c`, whose `Physbase` nothing called, and folding
   `taskstack.c` into the head of `finance.c`, where the original has it anyway (0x39ed4 then
   0x39ee4). Concatenating the four archives into one to save three entries does NOT work: LD
   stops at the end of the first member chain, and the second archive's symbols come out
   undefined.

3. ~~crt0~~ — **it was never broken.** The mismatch nine bytes into `_start` is the operand of
   `movel %a4,0x13b54`, i.e. `_base`, and it differs only because our TEXT is larger and DATA
   therefore starts later; both say DATA+0x2e. Mask the relocated fields and **crt0 is 0 bytes
   different**, and so is everything from 0x30000 to **0x31a70** — 6,768 bytes, ASM01 CRT0DATA
   FRONTEND OBJTREE WINDOW FILEUTIL DIALOG ASM02, unbroken.

   Masked, **DATA is 100.00 % identical**; the raw 99.44 % is entirely pointers waiting on the
   TEXT size. Bytes-in-place counts every address operand as wrong until TEXT is exactly
   80,678, so both raw figures understate how much is right.

4. ~~Archive members have to be interleaved, and LD's file table will not hold them~~ —
   **two of them did the work.** The 17 entries I said were needed was the wrong number,
   because it assumed all 25 members had to be placed. Only `strrchr.o` (0x31a6c) and
   `lmath.o` (0x31b7e) sit *among* the objects; the other 23 are the last 2,564 bytes of TEXT,
   where LD appends them anyway. Extracting just those two and listing them in the sequence
   took TEXT from **13.2 % to 67.0 %** in place — 74.7 % masked, with the first **70.7 %** one
   unbroken run to 0x3dedf.

   The two entries came from folding the six data-only modules (CRT0DATA, BLITMASK, TILEANIM,
   TOOLART, MINIMASK, LINECOL) into the module that follows each. That is *guaranteed*
   byte-neutral: they have no code, so no call can change encoding, and their data still
   precedes the other's.

   **Merging modules that have code is NOT free**, and it was worth measuring rather than
   assuming: packing the nine C runs into nine units took the link 272 bytes *smaller* and
   moved it away from the original, because a call between two modules in one unit becomes a
   4-byte `bsr` where the original has a 6-byte absolute `jsr`.

   Two mechanics the packing needed. hcc numbers local labels `L1, L2, …` per module, so two
   modules in one unit collide — and JAS does not diagnose a duplicate label, it runs off into
   the weeds and stemu reports a wild PC; the folded-in module's labels get its whole name as a
   prefix (SPRITES and SPRITEDR share four characters, so a truncated prefix collides again).
   And the packed unit is written *beside* the originals as `.MS` → `.LO`, never over them,
   because `build_prg` reads the same drive's `*.O` and needs the objects unmerged.

5. ~~The divergence at 0x3dedf~~ — **fixed, and it was the branch shim.** connect.s branches to
   a neighbouring routine's return tail three times (`bcs.b 0x0003dfbc` and two more).
   gnuas_to_jas was redirecting all three to a shared bare-`rts` shim at the end of the unit,
   which turned a 2-byte `bcs.s` into a 4-byte `bcs.w` and added the shim: +8 bytes, and every
   branch displacement downstream wrong. Two of the three targets already have labels in the
   source (`L3e0c4`, `L3e1cc` — these files name every label by address), so the rewrite now
   emits `L<addr>` and the third is planted on the preceding routine's final `rts`.

   And one more, immediately behind it: gen_sound's region ended at 0x430bc, but
   `g_snd_voice_noise` at 0x430b8 is six bytes and mouse.s's first item starts at 0x430be — a
   two-byte hole exactly where the match then stopped. END is 0x430be now.

   Together: TEXT in place **67.0 % → 88.6 %**, masked **74.7 % → 96.5 %**, and the unbroken
   run from 0x30000 reaches **0x43122** — every byte up to the first AES archive member.

   What is left is the last 2,564 bytes: the 23 AES/VDI/FFP members and ASM13 (the file
   selector) interleaved among them, which LD appends in its own order.

6. ~~The 23 AES/VDI/FFP members and ASM13~~ — **done, and TEXT and DATA are now exactly the
   shipped size.** LD appends archive members after every explicit object, in its own order, so
   no archive can produce the original's interleaving. All 23 are extracted and listed
   individually, with ASM13 between `aesform3.o` and `aesgraf2.o` where it belongs, and
   **LDFILE names no archive at all** — if something else ever needs a member, LD says so
   rather than silently appending it.

   Three things this cost, each of them a real constraint:

   * **The 60-file table again.** 23 more entries needed 16 more merges. The rule from step 4
     holds — merging is byte-neutral only when the merged modules do not call each other — so
     the pairs were picked from the call graph, and the measurement confirmed each one.
   * **`aes_call`/`aes_call2` finally separable.** libgem.s's copies duplicated `aescomn.o`,
     and the +78 bytes of step 3 were blamed on `fselex_tail` calling into them. With
     `aescomn.o` placed, the calls can be redirected to the member's — but only using the
     *archive's* spelling: DRI symbols there carry no leading underscore, and what we call
     `aes_call2` the archive calls `aes_call`. gnuas_to_jas rewrites `_aes_call2` → `aes_call`
     and `_aes_call` → `aes_do` after the underscore pass, and both routines move to ASM_SKIP.
   * **ASM99 must stay its own object.** It was being folded into ASM13 to save a file entry.
     But `fselex_tail` (in ASM13) calls `aes_call2`, and in one unit that becomes a 4-byte
     `bsr` where the original has a 6-byte absolute `jsr` — the routine came out two bytes
     short. External means absolute long; a separate object is what makes it external.

   Two smaller ones. `branch_size` now keeps `.w`: JAS accepts it, and where the source says
   `blt.w` the original really does have a word branch (`fsel_exinput` and its tail). And the
   extracted members are staged as **`.LB`, not `.O`** — `recon/build_image.py` globs the drive
   for `*.O`, and reading them as objects of ours put 52 wrong bytes in the byte-exact image.

7. ~~The −782 bytes of BSS~~ — **done; BSS is now exactly 116,498.** Under-allocation was 845
   bytes against a 64-byte double-allocation, and both halves were findable, because the
   relocation chains give a direct correspondence: for every relocated longword the two files
   share, the original's target and ours name the same object, so 391 original BSS addresses
   map to ours. Laying our declarations over the original's address list leaves exactly the
   bytes nobody declares.

   Four of them are real corrections the binary supports:

   * `g_problem_taken` is `short[10]`, not `[7]` — 0x6d9d2..0x6d9e6 is 20 bytes and the sibling
     tables (`g_problem_table`, `g_problem_votes`) are the same width. Only the first four are
     ever read, which is why the rest looked like a gap.
   * `g_frame_sprite` is `short[9]`, not `[8]`. Eight are the sprite frame counters (Ghidra
     names elements 5 and 7 `g_monster_active` and `g_explosion_state` — they are array
     elements, not neighbours); the ninth exists because history.c clears nine words.
   * `g_cwd_path` is `char[82]`, like `g_city_filename`.
   * **`gl_apid` was two variables conflated into one.** aescomn.o keeps its own inside the AES
     block (+38); the application keeps its own word at 0x730e6, which `gem_init` writes from
     `appl_init()` and `draw_window_object` reads. Ours had been *deleted* to silence LD's
     "Double def of _gl_apid", so every write landed in the library's block and the
     application's word was never allocated. It is `g_apid` now, with its own two bytes.

   The 64-byte double-allocation was `aes_pblock`: the AES parameter block at 0x72fcc is
   aescomn.o's own BSS (`_aespb` +0, `_aescont` +24, `_global` +34 — exactly the 24/10/30 the
   export names aes_pblock/aes_contrl/aes_global), and since step 6 put aescomn.o in the link
   we were allocating it twice. The one reference left in libgem.s goes through
   `gnuas_to_jas.ARCHIVE_ALIASES` to the member's spelling, the same mechanism aes_call uses.

   That leaves 834 bytes in four blocks that **nothing in the binary references** — no
   relocated longword in TEXT or DATA lands inside any of them, and the preceding object's own
   indexing stops short: `bssgap1` (4 @0x72edc), `bssgap2` (808 @0x7310e), `bssgap3` (2
   @0x75940) and `bssgap4` (20 @0x82414). They are declared for their size and given no type
   or meaning they cannot be shown to have. Leaving them out did not "cost nothing": it
   silently shifted every global after them.

8. ~~BSS placement~~ — **done; every BSS object is at its original address.** 2,519 of the
   4,818 relocated longwords used to point at the wrong BSS address; now none do. Two rules,
   both established by measurement rather than assumption:

   **Sozobon LD lays every object's `.bss` section down first, in link order, then the
   commons.** So the shipped binary's BSS is in two halves, and the boundary is visible: the
   last `.bss` section is aescomn.o's 64-byte AES block, ending at **0x7300c**. Everything
   below that line belongs to one object — a C `static`, or a `| ==== bss @ ASMnn ====` block
   in the hand-asm (a new marker both `gnuas_to_jas.py` and `verify_asm.py` understand, since
   a storage declaration has no address for the span table to place it by). `_break` and
   `traprtn` are the first two objects in BSS, so they can only be crt0's own; the power stack
   is power.s's; the draw/clip/LZSS state is gfxio.s's, `.globl` because render.s, cityfile.c
   and special_zones.c all reach it.

   **LD gives a common its address where it is FIRST MENTIONED**, walking objects in link
   order, and within an object hcc/jas emit initialised data, then functions, then the module's
   own commons, then everything it references. So a common defined in the module that owns it
   lands ahead of everything that module refers to, and one defined in a catch-all last object
   lands wherever its first *referrer* happens to be. That is the whole reason `data_bss.c`
   could not hold them: its declaration order is irrelevant, and the order that mattered was
   somebody else's reference order. The commons are distributed across the modules now, each
   run in the original's address order — which is exactly what the shipped addresses dictate,
   so the layout is evidence, not preference.

   The unreferenced blocks show the rule at its sharpest: `bssgap2` in `data_bss.c` went to the
   very end of BSS because nothing mentions it before the last object; moved to `boot.c` it
   lands at 0x7310e, where the shipped binary has it.

9. ~~The last four bytes~~ — **done: LIBM.A's fpconv.o is not linked at all any more.** The
   four (0x4388c in `fp_ultof`, 0x438bf and 0x438e3 in `fp_ftoi`, 0x4391c in `fp_ftoul`) were
   never ours: they are the archive's, and the differences say the tree's LIBM is a different
   *source revision*, not a different assembly of the same one — an `add.l %d4,%d4` where the
   shipped code has `asl.l #1,%d4` and two `addq.l #4,%a7` against our `addq.w` are assembler
   choices, but `cmp.w #0x40,%d0` against `cmp.w #0x40,%d4` is a different register allocation.

   `src/asm/ffp.s` already carried byte-exact transcriptions of those three, which is why
   `make prg` was unaffected; the link still took the member. LD pulls a member whole, so the
   fix was to supply the fourth routine too — `fp_ltof`, byte-identical to the archive's, added
   for completeness rather than because it differs — and drop fpconv.o from the extraction and
   from LDFILE. ASM14 stands in its place at 0x43832, and `recon/asm_objects.json` records it
   as the one object in that file that is a library member's span rather than hand-asm.

   Two details the swap needed. Each routine carries the **archive's own symbol name** beside
   ours (`fpltof`, `fputof`, `fpftol`, `fpftou`): the compiler emits calls to those and they
   appear in no source file, so without them nothing could resolve a long-to-float conversion.
   And `mangle_syms._library_keys` had to stop seeding the collision groups from fpconv.o —
   it was renaming our `fpltof` to a `_Qnnn` name to avoid colliding with the member we are
   replacing.

10. ~~The relocation chain's terminating 00~~ — **wired into link.sh as a post-link trim.**
    See the note at the top: the toolchain always writes that zero, the shipped file does not
    have it, so the release was trimmed. The step removes exactly one trailing `00` and only
    when the relocation section is non-empty.

## Where that left it

All ten done, and nothing after them: `make link` and `make prg` both produce SIMCITY.PRG byte
for byte, `link.sh` says `vs shipped: BYTE-IDENTICAL` in its own summary, and `make all` is the
gate that keeps it that way.

**The finished link, for anything that has to fit inside it.** LDFILE lists **60 files — exactly
LD's 60-file cap**, so nothing can be added without merging something first, and that constraint
is now permanent rather than incidental. 58 of the 60 contribute a section and appear in the load
map; the other two carry no section at all:

* `ASM99.JO` (28 bytes) — the catch-all `gnuas_to_jas.py` sends asm that belongs to no placed
  object to, so nothing is ever dropped silently. It holds `aes_call`/`aes_call2`, which the
  original takes from an archive member.
* `DATA_BSS.O` (294 bytes) — what is left of the catch-all data module after step 8 distributed
  the commons to their owning modules. A common is not a section, so it contributes no map row.

`recon/link_map.txt` is that load map, committed: one line per object in link order, with the full
names LD's own map truncates to eight characters. **docs/ARCHITECTURE.md's object table is
generated from it**, which is what lets that document regenerate identically on a clean checkout
with no `build/` present — the earlier version read `build/link/conout.txt` and silently produced a
table 39 rows short for anyone who had not just linked.
