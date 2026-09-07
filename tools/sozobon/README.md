# tools/sozobon — the Sozobon C Disk Release

The period toolchain, as distributed. **`README` (no extension) is the original Sozobon document and
is left exactly as it came** — it is a primary source, and it settles authorship questions the rest
of this tree can only guess at: the compiler is Tony Andrews, Johann Ruegg and Joe Treat, the
enhanced floating-point library is David Brooks', the AES/VDI bindings are Ian Lepore's, and `szadb`
is Don Dugger's and Ruegg's. This file is our note about what is here and which parts the
byte-identical build uses.

## What the build uses, and what it does not

| | |
|---|---|
| `BIN/JAS.TTP`, `BIN/LD.TTP`, `BIN/MAKE.TTP`, `BIN/ECHO.TTP` | **used.** The reconstruction assembles and links with these |
| `BIN/HCC.TTP` | **not used.** `tools/stemu/link.sh` copies HSC's `HCC.TTP` over it — they are different compilers and only the HSC one emits the shipped code (this one does not expand `osbind.h`'s trap macros, so every `Physbase()` becomes a call to a wrapper the shipped binary has no room for) |
| `BIN/TOP.TTP` | **not used.** The optimiser runs on the host, from `tools/top123` |
| `LIB/DLIBS.A` | **used**, and 24 of the 25 members the link pulls are byte-identical to what the game shipped. The copy that came with the Disk Release was corrupt — two bytes lost to FAT12 imaging, at offsets 35711 and 38013, which surfaced as LD "Bad reloc" — and has been replaced with a clean dLibs 1.2 archive |
| `LIB/LIBM.A` | **used** for the FFP float routines, and it is two people's work: the arithmetic members are David Brooks's FPLIB 2.0, the four int↔float conversions in `fpconv.o` are Sozobon's own FFP runtime (Johann Ruegg's) that FPLIB was built on. `fpconv.o` is the one member the tree does *not* take — that copy is a different revision, so `src/asm/ffp.s` supplies those four routines as object ASM14 |
| `GEMFST13/` | **used** — the AES/VDI bindings the game was built against |
| `GEMFST12/` | **not used.** Kept because it is the version with source, documentation and examples; its members are a different size, which is how 1.3 was identified as the one |
| `BIN/AR`, `GLOBS`, `NM`, `SIZE`, `SSED`, `CC`, `CCD`, `BATCHMON`, `SZADB` | not in the build path. `NM` and `SIZE` are handy for looking at objects; `SZADB` is the debugger, and the only binary here that needs supervisor mode |

Both `GEMFST12/` and `GEMFST13/` **are** in the repository (91 files), but the staging line in
`../../CLAUDE.md` excludes them from `git add -A`, so a stray extraction or a touched timestamp in
there can never be restaged by accident.

## LD's limits, measured rather than guessed

From `cmpi.w` against each table's count inside `LD.TTP`:

| | |
|---|---|
| files | **60** — the binding one. The byte-identical link uses all sixty |
| objects | 100 |
| symbols | 1000 |
| skips | 200 |

Plus a per-object size ceiling somewhere between 80 and 270 KB (a 273 KB `DATA.O` failed silently;
an 82 KB one links), `-b` for low-memory mode, and `-f` for a response file because TOS caps the
command line at 127 bytes. `LD` also keeps **every** object in that response file open at once,
which is why `tools/stemu`'s handle table is 256.

## Running these without a TOS ROM

They are Atari `.TTP` binaries, so they need either **`tools/stemu`** (a ROM-free user-mode 68000
emulator — what `make all` uses, about ten seconds) or **`tools/hatari`** (a real emulated ST).
`docs/sozobon-oscalls.md` is the static analysis of exactly which OS calls these binaries make; it
is the specification stemu implements, and the two are diffed there.

## The dialect

`hcc` is **K&R**: it rejects ANSI prototypes with typed parameters and every `(void)` parameter
list, `int` is 16 bits, and declarations must precede statements in a block. The reconstruction is
written that way throughout — see `docs/RUNNABLE-BUILD.md` for the full list of rules found by
compiling. Sozobon's own `<types.h>`, pulled in by `<stdio.h>`, already typedefs `LONG`, `WORD` and
`BYTE`, and a colliding typedef surfaces as a confusing "bad 2nd decl" at a `types.h` line number.
