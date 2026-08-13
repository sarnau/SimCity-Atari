# Toward a runnable SIMCITY.PRG

Separate from the byte-exact guarantees (`make check` compile-check + `make verify-asm`),
this track aims to **link the reconstruction into a working `.PRG`** using the original
Sozobon toolchain + dLibs/GEMFAST/FFP libraries, all driven on the host by the ROM-free
`tools/stemu` emulator. This is a *functional* build goal — not (yet) a byte-identical one.

Run it with `tools/stemu/link.sh` (writes `build/link/`).

## What works now ✅

- **The full Sozobon toolchain runs under stemu** — `HCC` (compile → `.s`), `JAS -o` (assemble
  → `.o`), and `LD -f` (link). The `CC` driver does *not* work (it spawns `cpp`/`top`/`jas` via
  `Pexec`, which stemu doesn't implement), so the recipe chains `HCC` then `JAS` explicitly.
- **All 42 C/data modules compile *and* assemble to Sozobon `.o`.** This is the first time the
  reconstruction has produced object files, not just passed a compile-check.
- **`LD` links objects + `DSTART.O` (crt0) + `DLIBS.A`/`LIBM.A`/`AESFAST.A`/`VDIFAST.A` into a
  `.PRG`** — verified on subsets. It resolves the dLibs (`main`, `strcpy`, `memcpy`, `brk`, …)
  and produces a load map (`-m`).
- **39 of the 42 objects link cleanly together.** The object list must be passed via an `LD`
  response file (`-f LDFILE`) because a TOS command line is capped at 127 bytes.

## Blockers remaining ⛔

1. **`DATA.O` is too big for LD.** `data.c` (546 KB of initializers — tile images, tables, RSC
   `OBJECT` trees, sprite frames) assembles to a 273 KB object, and the 1990-era Sozobon `LD`
   fails on it (produces no output, exit 1). Measured threshold: **`DATA_ART.O` (78 KB) links,
   `DATA.O` (273 KB) does not.**
   *Fix:* split `data.c` into ~5 modules of ≤~64 KB each (keeping the globals' definitions and
   externs consistent), so each `.o` stays under the limit.

2. **The hand-written assembly is not in the link.** `src/asm/*.s` are GNU-`as` (Motorola)
   syntax, not Sozobon/Alcyon `.o`, so the ~47 asm routines (and asm-defined globals) will be
   **undefined symbols** at link time — the code that calls `connect_tile`, `blit_bitmap`,
   `draw_line`, `sim_rand`, `sound_player`, the `draw_minimap_*` family, etc. won't resolve.
   *Fix options:* (a) transcribe the `.s` to Sozobon `jas` syntax and assemble with `JAS`, or
   (b) generate Alcyon-format `.o` directly from the already-byte-exact machine code +
   relocation info. Either produces linkable objects; (a) is more work but reuses `JAS`.

## Remaining steps to a running binary

1. Split `data.c` → link all 42 C/data objects. *(unblocks the C+data link)*
2. Produce Sozobon `.o` for the 6 asm modules → resolve the asm symbols.
3. Link the whole set; drive the remaining undefined-symbol list to zero (any missed
   library/glue).
4. Run the resulting `.PRG` under Hatari/TOS (or stemu once it grows enough AES/VDI) and debug.

Only after a clean functional link would a **byte-identical** rebuild (matching segment layout +
a diff against the shipped `SIMCITY.PRG`) even be on the table — that remains a separate, larger
milestone.
