# Toward a runnable SIMCITY.PRG

Separate from the byte-exact guarantees (`make check` compile-check + `make verify-asm`),
this track aims to **link the reconstruction into a working `.PRG`** using the original
Sozobon toolchain + dLibs/GEMFAST/FFP libraries, all driven on the host by the ROM-free
`tools/stemu` emulator. This is a *functional* build goal — not (yet) a byte-identical one.

Run it with `tools/stemu/link.sh` (writes `build/link/`).

## What works now ✅

- **The full Sozobon toolchain runs under stemu** — `HCC` (compile → `.s`), `JAS -o` (assemble
  → `.o`), and `LD -b -f` (link). The `CC` driver does *not* work (it spawns `cpp`/`top`/`jas`
  via `Pexec`, which stemu doesn't implement), so the recipe chains `HCC` then `JAS` explicitly.
- **All C/data modules compile *and* assemble to Sozobon `.o`.**
- **`LD` performs a full link of all 45 C+data objects + `DSTART.O` (crt0) + the libraries and
  resolves everything except the hand-asm.** The `-m` load map shows a real layout — text to
  ~0x14FCA (~85 KB), data to ~0x3F0xx (~255 KB) — with the libraries pulled in and satisfied:
  **dLibs** (`strcpy`/`memcpy`/`brk`/…), **FFP float** (`fpadd`/`fpmul`/`fpdiv`), and **GEMFAST
  AES/VDI** (`aesappl`/`aesform`/`aeswind`/`vdiattr`/…). The remaining unresolved symbols are the
  hand-asm routines, so LD writes a 350-byte stub instead of the final executable.

Two Sozobon `LD` limits had to be worked around (both discovered empirically):
- **Per-object size** — a single `.o` bigger than ~80–270 KB fails silently (`DATA.O` at 273 KB
  did; `DATA2.O` at 82 KB links).
- **Module count** — ≥47 object modules fail regardless of size (46 link, 47 don't).
- Plus `-b` (low-memory mode) and an `-f` response file (TOS caps the command line at 127 bytes).

## Blocker #1 — `data.c` too big for LD — **SOLVED** ✅

`data.c` (546 KB of initializers — two 320×256 screen bitmaps + the number/pointer tables)
assembled to a 273 KB object that LD rejects. `recon/split_data.py` splits it, **byte-for-byte
unchanged**, into 4 parts — `data.c` + `data2.c` (the tables) and `data3.c` + `data4.c` (the two
pixel arrays, ~82 KB `.o` each) — keeping every part under the size limit *and* the total at 45
modules (under the count limit). Every global keeps its single definition; cross-file references
resolve through the `simcity.h` externs. Re-run it (idempotent) after regenerating `data.c`.

## Blocker #2 — the hand-asm — remaining ⛔

`src/asm/*.s` are GNU-`as` (Motorola) syntax, not Sozobon/Alcyon `.o`, so the ~43 asm routines
(and asm-defined globals) are **undefined at link time** — `connect_tile`, `blit_bitmap`,
`draw_line`, `sim_rand`, `sound_player`, the `draw_minimap_*` family, etc. This is the only thing
between the current stub and a full-size executable.
*Fix options:* (a) transcribe the `.s` to Sozobon `jas` syntax and assemble with `JAS`, or
(b) generate Alcyon-format `.o` directly from the already-byte-exact machine code + relocations.
(a) reuses `JAS`; (b) reuses the verified bytes.

## Remaining steps to a running binary

1. ~~Split `data.c` → link all C/data objects.~~ **Done** — all 45 C+data objects + libraries link.
2. Produce Sozobon `.o` for the 6 asm modules → resolve the ~43 asm symbols (the only remaining
   undefineds); LD then writes the full executable instead of a stub.
3. Run the resulting `.PRG` under Hatari/TOS (or stemu once it grows enough AES/VDI) and debug.

Only after a clean functional link would a **byte-identical** rebuild (matching segment layout +
a diff against the shipped `SIMCITY.PRG`) even be on the table — that remains a separate, larger
milestone.
