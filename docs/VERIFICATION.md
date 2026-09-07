# Verifying the reconstruction

The reconstruction is clean K&R C (`src/*.c`) plus hand-written 68000 assembly (`src/asm/*.s`)
for the parts that were assembly in 1990. One command checks all of it:

```sh
make all
```

It runs the checks below in the order that fails fastest and ends with the only claim that
matters — that the rebuilt `SIMCITY.PRG` **is** the shipped one, all 257,576 bytes, sha256
`24a21af620593c5e4e597cf23f629fca547e0e996b03569817e86caad488571d`.

| check | what it proves | currently |
|---|---|---|
| `make check` | the C is accepted by the period compiler | 49 modules, 0 errors |
| `make verify-asm` | the hand-asm *is* the shipped machine code | 116 / 116 routines |
| `make verify-asm-syms` | no symbol the asm names is silently bound to another | 0 |
| `make verify-jas` | the period assembler encodes our asm the same way GNU as does | 1424 / 1424 forms |
| `make prg` | the compiled objects are the original's bytes | byte-identical |
| `make link` | …and the linker puts them where the original has them | byte-identical |
| `make verify-relocs` | every reference resolves to the address the original's does | 0 wrong |

A third, external check arrived on 2026-09-07: `sim_city_maxis.stx`, a Pasti dump of the **US
(Maxis) release**, a different physical disk from the one this repository was made from.
`recon/stx_extract.py` reassembles its 1,440 sectors, walks FAT12, and the `SIMCITY.PRG` that comes
off it is **the same sha256** — so the reconstruction matches two independent dumps of two
different pressings, not one file that could in principle have been mis-imaged.

    python3 recon/stx_extract.py sim_city_maxis.stx --compare simcity

That run also shows what the releases do *not* share: `SIMCITY.RSC` differs (the US disk carries the
Maxis address block, this repo's the Infogrames one — one extra OBJECT and TEDINFO, 90 bytes), and
`DESKTOP.INF` is the GEM desktop's own file. Same executable, localised resource file.

The last two are independent routes to the same file and both are worth having.
`make prg` **places** each object's bytes at the address the original has them and resolves the
fixups, so it isolates *what the compiler emitted*. `make link` is the real link — it must
additionally get every object's order, size and symbol placement right, which is where most of
the hard problems were.

---

## `make check` — the C compiles

Compiles the 49 reconstructed C modules with the compiler the original was built with: **HSC's
fork of Sozobon C** (`tools/hsc/HCC.TTP` — "Sozobon 1.33i", `hcc` v121; `int` is 16 bits, floats
are FFP). Note *HSC's*: the stock Sozobon build in `tools/sozobon/BIN` is a different program and
emits different code.

`hcc` is an m68k binary, so `tools/stemu/build.sh` runs it under **stemu**, a ROM-free user-mode
68000 emulator — no TOS ROM, no Hatari, about ten seconds. It stages a throwaway GEMDOS drive
(the toolchain plus an 8.3-name copy of the tree from `recon/gen_atari_build.py`), runs
`MAKE.TTP`, and exits non-zero if the build is not clean, so the target genuinely gates.

```
  errors:         0
  warnings:       3
  reached CHECK_DONE: yes
```

The three warnings are `Function should return a value` in `SCHEDULE.C`, `SPRITES.C` and
`TERRAFOR.C` — functions that fall off the end where the original's do too, and whose callers
ignore the result. They are expected; errors are not.

## `make verify-asm` — the assembly is the shipped machine code

`recon/verify_asm.py` assembles each routine delimited by a `| ---- name @ 0xADDR (N bytes) ----`
header and diffs it against the shipped binary:

1. Assembles the whole module in one unit with **m68k-elf-as** (GNU as, Motorola mode), each
   routine at its real load address via `.org`, every referenced symbol `.set` to its address.
2. Links with `.text` at VMA 0 so absolute references and cross-routine short branches encode
   exactly as shipped.
3. Compares each routine's bytes to the original at `ADDR`.

Thirteen modules, 116 routines: `connect.s`, `ffp.s`, `geom.s`, `gfxio.s`, `libc.s`, `libgem.s`,
`mem.s`, `mouse.s`, `power.s`, `render.s`, `rng.s`, `sched.s`, `sound.s`. A pass prints
`116 verified byte-exact, 0 failed`; a mismatch names the routine and the first differing offset.

`| ==== bss @ ASMnn ====` blocks are storage declarations, not code — they assemble to no bytes
and are skipped.

## `make verify-asm-syms` — no symbol binds to the wrong thing

Sozobon's object format truncates every symbol to **eight characters including the leading
underscore**, and the linker merges two that collide without saying so. That is not a theoretical
hazard: it is how `sound_stop` came to call itself (`_sound_s`), and how the LZSS codec came to
read and write one variable for all seven of its state words (`_g_lzss_`).

`recon/check_asm_symbols.py` takes every name the assembly references and requires the tree to
define it **under exactly that name** — or, for names redirected to a library member's spelling,
through `gnuas_to_jas.ARCHIVE_ALIASES`. Anything that only resolves by truncation is reported.

## `make verify-jas` — the period assembler agrees

The link assembles through Sozobon `jas`, not GNU as, and `jas` mis-assembles some instructions
**with no diagnostic**: `btst/bset #n,dR` took a long immediate, and `movep` dropped its
displacement word and swapped the register fields in the memory-to-register direction. Both
corrupted everything downstream of them, because a missing word makes the next instruction decode
as the displacement — the `movep` bug had silently broken the entire renderer.

`recon/jas_roundtrip.py` takes every distinct instruction form in `src/asm/*.s`, runs it through
the same translation the link uses, assembles the original with m68k-elf-as and the translation
with `jas`, and compares the machine code. 1424 forms; 540 branch/call forms are deliberately not
compared (their displacements depend on layout). DRI keeps a relocation's addend in the field
while ELF keeps it in the relocation, so the DRI relocation table supplies the mask.

Needs `make link` to have run once, for the `jas` drive.

## `make prg` / `make link` — the binary

```sh
make prg     # place the objects at their original addresses, resolve fixups, compare
make link    # the real link; its summary ends with a "vs shipped" line
```

Both must print byte-identical. `make link` writes `build/link/c/SIMCITY.PRG`; `make prg` writes
`build/SIMCITY.PRG` and exits non-zero unless `cmp` against `simcity/SIMCITY.PRG` is silent.

One byte of `make link`'s output is not the toolchain's. Sozobon `ld` terminates the relocation
chain with a zero byte — every Sozobon-linked binary in `tools/` has one — and `SIMCITY.PRG` does
not, so the release was trimmed by a byte after linking. `link.sh` reproduces that trim as an
explicit post-link step, guarded to a single trailing `00`.

## `make verify-relocs` — the references point where the original's do

Byte-identity of a *function* is measured with the relocated fields masked out — every call target
and global reference, about 17,600 bytes of TEXT — so a function can be byte-exact and still read
the wrong variable. `recon/verify_relocs.py` checks the fields themselves: for each relocation in
our objects it resolves the target and compares it to what the original references at the same
place. Defaults to `build/link/c`, so it needs no arguments after a build.

```
   target matches original: 2727
   target DIFFERS         : 0 in byte-exact functions, 0 elsewhere
```

The "not resolvable here" count is names whose 8-char truncation is shared by two symbols; those
are covered by `verify-asm-syms` instead.

## Prerequisites

| Target | Needs |
|---|---|
| `make check` | nothing but the tree — `tools/stemu/build.sh` builds the emulator on first run |
| `make link`, `make prg`, `make verify-relocs` | the same, plus `m68k-elf-as`/`-ld`/`-objcopy` for `prg`'s hand-asm |
| `make verify-asm`, `make verify-jas` | `m68k-elf-as` / `-ld` / `-objcopy` (GNU binutils) |
| running it | see [tools/hatari](../tools/hatari/) — an emulated ST with a TOS 1.04 ROM |

Override the assembler binaries with `AS` / `LD` / `OBJCOPY`.

**No live Ghidra is required.** `verify_asm.py` reads its symbol→address table from
`recon/ghidra_export.json` plus the address comments in `include/simcity.h`, and applies the
relocation chain to `simcity/SIMCITY.PRG` itself, so the reference bytes are computed rather than
fetched. (Refreshing the export from the Ghidra DB — `recon/export_ghidra.py` — does need the GhidraMCP API
at `127.0.0.1:8089`, as does pushing a snapshot-side comment fix back with
`recon/reapply_plates.py`; both are authoring steps, not verification ones. Probe that API from
Python: `curl` and `nc` are blocked in the agent sandbox and fail exactly like a closed port.)

## What none of this proves

That the reconstruction is *right*, only that it is equivalent. Byte-identity constrains the code
and says nothing about the names, the types or the comments — those are the analysis, and they can
be wrong in a build that matches perfectly.

That is not hypothetical. In the first week of September 2026, with every check above green, a
sweep of the tree found: three comments calling `btst #10` animation when bit 10 is `TILE_ZONE`
(one of them in a Ghidra plate, from where it was being republished into `docs/FUNCTIONS.md`); a
header comment describing 8×8 tiles as 16×16 and the offscreen as 160 scanlines when it is 152;
and, in the notes, seven `name@address` citations pointing at the wrong function or global. None of
it could move a byte, and none of it was caught by anything on this page. The mechanical checks
that *did* catch it were of a different kind — cross-checking every cited address against
`include/simcity.h`, validating every `TILE_*` name/value pair in every comment, and measuring the
geometry on an emulated ST — and they are worth re-running when a claim starts being repeated. It also says nothing about behaviour under a real TOS:
the linked binary is exercised separately, by driving it on an emulated ST (see
[tools/hatari](../tools/hatari/)), which is where the scheduler deadlock, the `get_tile_at_pixel`
sign bug and both `jas` encoding bugs were actually found — and, later, where the offscreen's real
height and the graph labels' glyph set were settled by dumping emulator memory (`pause`, then
`debug savebin`) and comparing it with the screen.
