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

## run.sh — run the linked SIMCITY.PRG under TOS + GEM (see it / debug it)

`build.sh` compiles the reconstruction; **`run.sh` runs the linked binary** so you can watch
it execute on a real (emulated) ST and catch runtime crashes.

```
tools/hatari/run.sh [recon|orig] [play|shot]
```
- `recon` (default) runs `build/link/c/SIMCITY.PRG` (run `make link` first); `orig` runs the
  shipped `simcity/SIMCITY.PRG` as a control (it boots to the SimCity title — proves the harness).
- `play` (default) opens a visible color window at real speed with sound — you drive it.
- `shot` is the automated/debug mode: it records the emulated screen to a PNG-codec AVI, extracts
  the **last frame** to `build/hatari/run/screen.png` (with `ffmpeg -update 1`), traces CPU
  exceptions, and prints a **crash summary**.

How it works: the GEM app loads `SIMCITY.RSC` by name, so the resource file + a few sample cities
are staged next to the PRG on a GEMDOS `C:` drive; `--auto 'C:\SIMCITY.PRG'` autostarts it. SimCity
runs in **low-res colour** (it ships palettes) → `--monitor rgb`. Needs Hatari (`brew install
hatari`) + a TOS 1.04 ROM (`TOS=…tos104us.img`, same default as `build.sh`).

**Reading the crash summary.** `--trace cpu_exception` logs *every* exception, so the summary keeps
only the fault vectors (2 bus / 3 address / 4 illegal / 5–8) **with PC in program RAM** — normal OS
traps (TRAP#1/2/13, Line-A/F) and TOS's harmless boot-time hardware probes (bus errors at `PC=$fcxxxx`
in ROM) are filtered out. First run of the reconstruction: it boots, autostarts, makes GEMDOS/AES/VDI
calls, then hits **`exception 3` (address error) at `PC=0x24526`** — op `0x3028` = `move.w 0x15(a0),d0`,
a **word read at an odd offset** (inherently unaligned on the 68000) → a struct-alignment / bad-pointer
bug in the reconstruction. Mapping a program-RAM PC back to a function needs a symbol map for the
linked binary + the GEMDOS load base — the first task of the runtime-debugging phase.

---

# Driving the game: the MCP socket harness

`build.sh` and `run.sh` above boot something and watch it. They cannot click, so they cannot
get past the title screen. `mcp-run.sh` can: it runs the **MCP-patched Hatari**
([Hatari-with-MCP](https://github.com/sarnau/Hatari-with-MCP)) — stock Hatari plus a
`--mcp-socket` option — and feeds it a script of commands, one per line.

```
tools/hatari/mcp-run.sh <prg> <script|-> [tag]
```
```
CITIES=$PWD/simcity/DETROIT.CTY \
  tools/hatari/mcp-run.sh simcity/SIMCITY.PRG tools/hatari/load-city.mcp shipped
tools/hatari/cmpshots.py build/hatari/mcp/shipped/3-city.png build/hatari/mcp/mine/3-city.png
```

Override `HATARI_MCP` and `TOS` if they are not in `~/Downloads/Hatari` — TOS **1.04**,
never EmuTOS. `CITIES` says what else goes on the emulated drive; set it to one file to
make the game's selector unambiguous. It is split on **newlines**, not spaces — this repo's
own path has a space in it, and word splitting used to copy nothing at all, which shows up
as an empty file selector and TOS's "cannot find the folder or file" alert. Output (screenshots, `hatari.err`) lands in
`build/hatari/mcp/<tag>`.

`mcp.py` is the client on its own if you want a live session; `cmpshots.py` diffs two frames
and crops the difference.

## Coordinates

**ST pixels — half of what a 640×400 screenshot shows.** A map tile is 8 of them. A zone is
anchored at the tile you click and grows right and down, not centred on it.

| tool | | tool | |
|---|---|---|---|
| bulldozer | 12,46 | road | 35,46 |
| power lines | 12,61 | railroad | 35,61 |
| park | 12,78 | residential | 35,78 |
| commercial | 12,94 | industrial | 35,94 |
| police | 12,110 | fire station | 35,110 |
| stadium | 12,126 | coal power | 35,126 |
| seaport | 12,140 | airport | 35,140 |

Menu bar: File 70,4 · Options 130,4 · Disasters 205,4 · Windows 280,4. From Windows,
`mouse rel -60 12` is Maps, `-60 19` Graphs, `-60 44` Evaluation. From File, `+10 33` is
Load City and `+10 51` Save As.

## Measuring, not just watching

The debugger is on the same socket, so a script can stop the machine and read its memory. That is
how the map view's real height and the graph's glyph set were settled — questions no amount of
screenshotting answers, because both were about bytes the screen only partly shows.

```
pause
debug savebin /tmp/sc-screen.bin $3f8000 $7d00     # 320x200x4 = 32000 bytes of screen
debug savebin /tmp/sc-buffer.bin $64a6e $6000      # whatever you are comparing it against
resume
```

`pause` before and `resume` after means several dumps come from **one instant**, which matters the
moment a sprite moves between them. `debug m $addr` prints a hex dump inline, and `debug r` returns
the registers.

**`OK 0` does not mean "unsupported".** Some debugger commands print through Hatari's own logging
rather than the channel the MCP patch captures, so the socket answers `OK 0` and the output lands in
**`build/hatari/mcp/<tag>/hatari.err`**. `help` and every `info` subcommand behave this way — reading
`OK 0` as "not implemented" is what made me derive the load base by hand when the debugger would
have printed it.

**Turning a Ghidra address into a runtime one.** Add `load_base - 0x30000`. Ask the debugger for the
base rather than guessing:

```
pause
debug info basepage          # output goes to hatari.err, not the socket
```
```
Process basepage (0x12496) information:
- TPA start      : 0x012496
- Text segment   : 0x012596      <- the load base
- Data segment   : 0x0260bc
- BSS segment    : 0x04febc
```

It has been `0x12596` in every run so far, but read it rather than assuming it. Without a log, the
cross-check is to find a run of *unrelocated* data in the dump and match it against the file:

```python
tiles = prg[0x65ca6 - 0x30000 + 0x1c:][:961*32]    # tile images: pure pixels, no relocations
base  = ram.find(tiles) - (0x65ca6 - 0x30000)
```

Relocated code will **not** match the file — searching for TEXT bytes finds nothing and looks
exactly like a wrong base. Two more traps in the same corner:

- **A dump of zeros is ambiguous.** It can mean the address is wrong, or that the program never
  reached the state you assumed. Mine were zeros at correct addresses because no city had loaded.
  Look at the screenshot before re-deriving anything.
- **Screen RAM is above 1 MB** — `0x3f8000` on a 4 MB ST, from `_v_bas_ad` at `0x44e`. A 1 MB dump
  of "all of memory" does not contain the screen.

## Four things that will waste your afternoon

- **`mouse abs` re-homes through the top-left corner** before it moves — it slams a large
  negative delta so GEM clamps the cursor, then moves by exactly +x,+y. That is what makes
  it reliable without knowing the TOS version, and it also **closes any open menu**. Open a
  menu with `mouse abs`, then pick the item with `mouse rel`, or the item is never clicked
  and nothing happens.
- **The tool-palette label lags.** Click a tool and screenshot immediately and you read the
  *previous* tool's name; it only repaints on the next mouse move. Four different icons
  reported STADIUM before this was spotted. Nudge the mouse before reading it — or read the
  yellow highlight box instead, which is immediate.
- **One client at a time on the socket.** A connection per command gets "another client is
  already connected"; hold one open (`mcp.py` does).
- **`debug <cmd>` replies `OK <n>` and then n more lines.** Read them or every later reply
  is off by one.

## Frames are not reproducible — three moving parts

The same binary does not reproduce its own screenshots, so a raw frame diff between two
builds means nothing until you know which of these you are looking at:

| what moves | why | what to do |
|---|---|---|
| the terrain | `terraform.c` seeds the generator from the VBL clock (`g_mapgen_rng[0] = g_vbl_ticks`), so every new city is different, in every build | compare a **loaded** city, not a generated one |
| sprites | a train or helicopter one tile along is two runs sampled a sim tick apart | ignore, or match the tick |
| the Maps view box | drawn in XOR, and it blinks | sample several frames: both builds produce the *same two* frames, only the phase differs |

And the mouse cursor is drawn into the frame, so park it somewhere fixed before the shot.

Measured, for the record: with a loaded city and the pointer parked, the shipped
`SIMCITY.PRG` and a reconstruction build agree on the title screen, the file selector, the
city, the Graphs window and the Evaluation dialog at **0 of 256,000 pixels**, and on the
Maps window at 0 once the blink phase is matched.
