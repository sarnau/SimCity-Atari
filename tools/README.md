# tools/ — the Sozobon C toolchain that built SimCity

`tools/sozobon/` is the **Sozobon C "Disk Release"** — verified (below) to be the
exact compiler + library set the original `SIMCITY.PRG` was built with.  These are
Atari ST `.TTP` executables; they run under **Hatari** (there is no user-space TOS
emulator), producing GEMDOS `.PRG` output.

## Why this version (verification)
Ten Sozobon distributions were fingerprinted against the binary.  The FFP library is
the discriminator — its routines are self-contained (register math, no relocations),
so they byte-match exactly:

- **SimCity's `fp_add` byte-matches this disk's `LIB/LIBM.A` (FPLIB 2.0, David Brooks)**
  — md5 `b78cf257e01d`.  Every *other* Sozobon (1.0, V_291, PDATS240, XEST 215) ships
  the older Sozobon FFP (`803c48c9a424`), which does **not** match.
- Corroborated by the optimizer: SimCity's heavily peephole-optimized code fits this
  disk's larger `TOP.TTP` (35911 B, md5 `43979509ad0b`), not the early `72d1…` one.

Matching component hashes (md5, first 12):

| File | md5 | Provenance |
|---|---|---|
| `BIN/HCC.TTP`   | `da2f62c78e3e` | Sozobon compiler (78619 B) |
| `BIN/TOP.TTP`   | `43979509ad0b` | peephole optimizer (35911 B) |
| `LIB/LIBM.A`    | `b78cf257e01d` | FPLIB 2.0 (FFP) — **byte-matches SimCity** |
| `LIB/DSTART.O`  | `a46c1c07338f` | dLibs 1.2 crt0 (identical across all releases) |

## Contents (`tools/sozobon/`)
```
BIN/       CC HCC TOP JAS LD AR MAKE NM SIZE SSED SZADB GLOBS ECHO (.TTP)
INCLUDE/   Sozobon system headers
LIB/       DSTART.O (crt0) + DLIBS.A (dLibs 1.2) + LIBM.A (FPLIB 2.0) + AES.O
GEMFST12/  GEMFAST 1.2 (LIB/AESFAST.A + VDIFAST.A + GEMFAST.H) - the version SimCity used
GEMFST13/  GEMFAST 1.3 (newer, bundled on the same disk)
DOC/       docs
```
Filenames were de-padded from the FAT12 trailing-space form (`DLIBS.A  ` -> `DLIBS.A`).

## Relation to the build
The `Makefile` links **directly** against these archives (`SOZO = tools/sozobon`):
`LIB/DSTART.O` + `LIB/DLIBS.A` + `LIB/LIBM.A` + `GEMFST12/LIB/AESFAST.A` + `VDIFAST.A`.
The compiler/assembler/linker here (`HCC`/`JAS`/`LD`) drive the actual `make` inside Hatari.

These supersede an earlier `lib/` import of the same libraries from
`ggnkua/Atari_ST_Sources`: `DSTART.O`, `LIBM.A`, `AESFAST.A` and `VDIFAST.A` were
byte-identical, and `DLIBS.A` differed - the copy here is the one from the matched
Disk Release, so `lib/` was removed as redundant.

Library source, if a rebuild-from-source is ever needed, is `GEMFST12/SOURCE` here
plus `DLIBS.SRC` / `FPLIB.SRC` on the same original disk.
