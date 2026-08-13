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

## The Sozobon C dialect (K&R)

Sozobon `hcc` is a **K&R** compiler — this shapes the whole reconstruction, and is why the C
compiles cleanly under it. It **rejects** every ANSI prototype with typed parameters
(`int f(short x);`) and all `(void)` parameter lists; it **accepts** empty prototypes (`int f();`),
K&R definitions (`int g(x) short x; { … }`), `typedef enum { … }`, and `unsigned long long`. So the
sources are K&R throughout — empty `()` prototypes plus `RET name(a, b) TYPE a; TYPE b; { … }`
definitions. `recon/kr_convert.py` did the original conversion; the generators emit K&R, and
`recon/gen_atari_build.py` down-converts any remaining ANSI `(void)` params to `()` for the build.

Other Sozobon rules found by compiling (they explain constructs across `src/` and the generators):

- **`int` is 16-bit** (== `short`) — see the `int`-vs-`short` convention in `CLAUDE.md`.
- `NULL` must be defined (in the prelude); the float `f` suffix (`1.0f`) is rejected; **declarations
  must precede statements** within a block; `gemdos()`/`bios()` return `long` (callers rely on it).
- **`&array` and `&function` are "not lvalue"** (K&R decays them), so the data tables reference
  arrays/functions **bare**, never `&name`; a `char *` pointing at a printable string is inlined as
  a string literal.
- Sozobon's own `<types.h>` (pulled in via `<stdio.h>`) already `typedef`s `LONG`/`WORD`/`BYTE`; a
  colliding typedef surfaces as a confusing "bad 2nd decl" at a `types.h` line number.

## Blocker #1 — `data.c` too big for LD — **SOLVED** ✅

`data.c` (546 KB of initializers — two 320×256 screen bitmaps + the number/pointer tables)
assembled to a 273 KB object that LD rejects. `recon/split_data.py` carves it, **byte-for-byte
unchanged**, into 3 parts — `data.c` (all the number/pointer tables, ~110 KB `.o`) plus one file
per oversized screen bitmap, each named after its array: `title_screen.c` and
`scenario_select.c` (~82 KB `.o` each) — keeping every part under the size limit *and* the total
at 44 modules (under the count limit). Every global keeps its single definition; cross-file
references resolve through the `simcity.h` externs. Re-run it (idempotent) after regenerating
`data.c`; it re-merges its own carved files first, so the split always reflects the latest `data.c`.

## Blocker #2 — the hand-asm — in progress 🔧

`src/asm/*.s` are GNU-`as` (Motorola) syntax; the ~43 asm routines are undefined at link time.
The approach is (a): translate the `.s` to Sozobon `jas` syntax and assemble with `JAS`.
`recon/gnuas_to_jas.py` does this — the pipeline is **proven** (translate → `JAS` → linkable `.o`
with the right symbols). The translation rules, all found empirically because JAS **crashes with
no diagnostic** on anything it dislikes (so each fix is a bisect):

- registers lose `%`; known globals get a leading `_` (Sozobon C ABI); `(disp,reg)` → `disp(reg)`
- the branch size suffix `.s` is dropped (it crashes JAS); hex immediates → decimal; output CRLF
- `.word 0x… | <instr>` hand-encodings become the real instruction from the comment (minus any
  trailing `(note)`); a `.word` whose comment isn't an instruction (Line-A) stays `dc.w`
- absolute-address `jsr 0xADDR.l` → `jsr _symbol` via the Ghidra map; `.long` → `dc.l`
- everything is concatenated into ONE object (labels module-prefixed) to stay under LD's ~46-object
  count limit; absolute-address code shares (e.g. geom's `rc_intersect_ret0`) get local shims

**Status:** `rng.s` and `mouse.s` translate and assemble cleanly (`.o` with correct symbols);
`geom.s` needs its shim. `connect.s` (151 `.word` hacks), `render.s` (54 `.word` + absolute
`jsr`s + a `.long` jump table), and `sound.s` still crash JAS on some construct and need
per-module debugging.

### The deeper obstacle: position-dependent addressing

Syntax is the easy half. The hand-asm has **~105 position-dependent references** — PC-relative
loads with fixed displacements (`lea -0x69c(pc),a3` gets the sound driver's data base), absolute
`jsr 0xADDR.l`, and branches to `symbol+offset` — that are only correct at the **original load
addresses**. A relocatable link places code and data at different addresses, so every such
reference points at the wrong place unless it is turned into a **symbolic** reference the linker
can fix up. That needs, per reference: the instruction's own address (→ track PC while
translating), the Ghidra symbol at the *target* address, and — where a target lands mid-array or
mid-function (no exact symbol) — a synthetic symbol. Only the exact-address `jsr` case is handled
so far. This is the real scope of "runnable": it is closer to the byte-identical-layout problem
than to a syntax port, and is the main work remaining. Until then the two clean modules prove the
`JAS` pipeline but the whole asm unit can't yet be relinked correctly.

## Remaining steps to a running binary

1. ~~Split `data.c` → link all C/data objects.~~ **Done** — all 45 C+data objects + libraries link.
2. Produce Sozobon `.o` for the 6 asm modules → resolve the ~43 asm symbols (the only remaining
   undefineds); LD then writes the full executable instead of a stub.
3. Run the resulting `.PRG` under Hatari/TOS (or stemu once it grows enough AES/VDI) and debug.

Only after a clean functional link would a **byte-identical** rebuild (matching segment layout +
a diff against the shipped `SIMCITY.PRG`) even be on the table — see the assessment below.

## Byte-identical rebuild — assessment

A byte-identical rebuild is attractive because the hand-asm already assumes fixed addresses, so a
matching layout would make its position-dependent references valid. But it hinges on one thing:
**does the reconstructed C compile to the original bytes?** `recon/measure_c_match.py` measures it
— it extracts each C function's compiled text from the Sozobon `.o` and diffs it against the same
function in the original image. The answer:

> **~7% overall byte-match; no function above ~13%.**

So the compiled C shares almost nothing with the shipped code at the byte level. That is expected
and by design: Track B is a *faithful, readable* reconstruction (renamed variables, structured
control flow), **not a matching decompilation**. Sozobon's register allocation, instruction
selection and ordering differ from the original throughout.

**Conclusion — both the runnable and the byte-identical paths converge on the same wall:** the C
is not a matching decompilation. A byte-identical binary would require re-deriving all ~370 C
functions so the compiler re-emits the exact original instructions (7% → 100%) — effectively
redoing the entire C reconstruction as a byte-matching decomp, function by function. That is the
largest possible scope of work, far beyond either the data split or the asm translation done so
far. The verified guarantees the project *does* provide — a clean compile and byte-exact
**assembly** (47/47) plus extracted data — stand; whole-binary byte-identity does not follow from
them.
