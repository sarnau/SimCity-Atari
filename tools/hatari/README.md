# tools/hatari — build the reconstruction with real Sozobon C under Hatari

The Sozobon toolchain in `tools/sozobon` is Atari `.TTP` (m68k) — it runs only on
TOS. `build.sh` drives it **headlessly** under [Hatari](https://hatari.tuxfamily.org/)
(installed via `brew install hatari`, tested with 2.6.1), so the reconstruction can be
compiled with the exact compiler the original was built with — no host cross-compiler.

## Usage
```
tools/hatari/build.sh          # compile-check every C module (hcc + jas)
```
Needs a TOS ROM. Default `TOS=/Users/sarnau/Documents/Aranym_files/tos104us.img`
(TOS 1.04 US — the 1990-era match). Override any of `TOS`, `WORK`, `VBLS`, `TMO`.

## How it works (the non-obvious bits)
- **GEMDOS drive**: `hatari -d <dir> --gemdos-drive C` maps a host dir to `C:`.
- **Autostart can't pass args**: `--auto <prog>` does `Pexec(prog, "")` — an *empty*
  command line. So we autostart **`MAKE.TTP`** (needs no args; reads `MAKEFILE` from its
  cwd) placed at the drive root. `recon/gen_atari_build.py` emits the flat 8.3 source
  tree + a Sozobon-syntax `MAKEFILE`.
- **Console capture**: `--conout 2 --bios-intercept on` sends the tools' output to host
  stdout. **Timed exit**: `--run-vbls N` (no clean quit needed). `--fast-forward on`.
- Do **not** use `SDL_VIDEODRIVER=dummy/offscreen` — dummy stops the GEM desktop coming
  up so `--auto` never fires; offscreen needs OpenGL. Use the default window.

## GEMDOS / Sozobon constraints the generator handles
- **8.3 UPPERCASE filenames**: modules are truncated to unique ≤8-char names; the 3
  include lines are rewritten to bare 8.3 headers; sources sit flat so cpp finds headers
  in cwd. The `cc`/`ccd` driver dispatches by suffix **case-sensitively** and rejects
  `HELLO.C`, so the MAKEFILE calls the passes directly (`hcc`→`jas`; `top` optional).

## Sozobon is a K&R compiler — dialect findings (probed empirically)
| Construct | Sozobon hcc |
|---|---|
| `int f(void);` / `void (*p)(void);` | **rejected** — no `(void)` param lists |
| `int f(short x);` (ANSI prototype, typed params) | **rejected** |
| `int g(x) short x; { }` (K&R definition) | OK |
| `int f();` (empty K&R prototype) | OK |
| `typedef enum {…} E;` , `unsigned long long` | OK |

So faithful Sozobon-buildable source must be **K&R**: empty `()` prototypes and
`RET name(a,b) TYPE a; TYPE b; { … }` definitions (bodies are unchanged — hcc accepts
the ANSI expressions/statements). `gen_atari_build.py` already down-converts `(void)`→`()`;
full prototype-stripping + K&R definition conversion is the remaining step. Other issues
found: the Ghidra type `TerminatedCString` needs a typedef, and 3 duplicate global names
(`g_census_changed`, `g_powered_zone_count`, `g_total_zone_count` — distinct addresses,
same name) must be de-duplicated.

## Proven working
`hello.c` compiles (`hcc`→`jas`→`ld`) and the linked `.PRG` **runs and prints** under
TOS 1.04. The DiskRelease `DLIBS.A` shipped here was corrupt (2 bytes from FAT12 imaging,
offsets 35711/38013 → ld "Bad reloc"); it has been replaced with the byte-clean dLibs 1.2
archive (crt0/FFP/GEMFAST were already fine).
