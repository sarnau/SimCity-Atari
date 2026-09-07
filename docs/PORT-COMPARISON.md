# The Atari ST version against SimCity Classic for the Macintosh

Two releases of the same game, six years and a delivery medium apart: `SIMCITY.PRG` (10 June 1990,
one 720 K floppy) and **Sim City Classic version 1.5** for the Macintosh (CD-ROM, needs QuickTime
2.5). This is what a byte-level comparison says about them — the file formats, the scenarios, and
what each package contains.

Reproduce any of it with `recon/mac_city.py`; the Mac side wants the file's **data fork**.

## The city file is the same record, minus a header

| | Atari `.CTY` | Mac city |
|---|---|---|
| size | **27,248** | **27,120** |
| 128-byte header | version word, 20-byte name, `CITYMCRP` at +0x41 | *absent* |
| six history series | 6 × 480 B | identical layout |
| scalar block | 240 B | identical layout |
| map | 120 × 100 × 2 B = 24,000 B, big-endian | identical layout |

The Mac has no header because the Finder keeps the name and file type; the Atari, on a FAT12 floppy
with 8.3 names, carries them inside the file. Everything else is the same structure at the same
offsets, and both machines are 68000 big-endian, so **conversion is a header, not a translation**.

That is demonstrated rather than argued. `recon/mac_city.py to-atari` prepends the header the game
itself writes (`header_cityfile` in `src/cityfile.c`), and the result loads in the **shipped 1990
binary** under Hatari:

    python3 recon/mac_city.py to-atari "SimCity/Cities ƒ/Big City" BIGCITY.CTY --name BigCity

![a Macintosh city in the Atari game](img/mac-city-in-atari.png)

`to-mac` goes the other way and round-trips exactly. Maxis documented the same asymmetry from the
other side: the Mac ReadMe tells you to use **"Export PC Readable"** for cross-platform saves,
because a normal Mac save "will most likely crash" the PC version — the missing header again.

**A detail the data model had wrong.** That first header word is described as a format version, and
the game writes 13 in it. The shipped scenarios carry **4, 7 and 10**, and `load_city` never reads
it: the loader checks only that it got exactly 27,248 bytes. Whatever the word means, it is not a
version and nothing validates it.

## The scenarios are the same eight cities

Comparing each Mac scenario against the Atari `.PSN` (which is the same record LZSS-compressed):

| scenario | history | scalars | map: raw | by tile id | traffic overlays folded out |
|---|---|---|--:|--:|--:|
| Dullsville | identical | 1 byte | 282 | 12 | **0** |
| San Francisco | identical | 1 byte | 3099 | 329 | 63 |
| Hamburg | identical | 3 bytes | 3097 | 245 | 67 |
| Bern | identical | 1 byte | 2811 | 486 | 10 |
| Tokyo | identical | 3 bytes | 3295 | 250 | 64 |
| Detroit | identical | 1 byte | 3297 | 327 | 92 |
| Boston | identical | 1 byte | 2937 | 204 | 65 |
| Rio | identical | 1 byte | 4197 | 563 | 37 |

*(of 12,000 tiles)*

Three kinds of difference, none of them city content:

- **Flag bits** — mostly `TILE_POWERED`, which `init_loadcity_sim` recomputes on load anyway.
- **Road traffic overlays** — a road drawn at `base+16` (light traffic) or `base+80` (heavy) is the
  same road tile; fold those onto their base orientation and Dullsville matches exactly, the rest to
  within 0.08 %–0.77 %.
- **Animation phase and a little growth state** — the residue is industrial smoke frames, the
  nuclear swirl, and a handful of residential tiles at different population levels.

The scalar differences are as small as they look: the Atari saves `sim_speed = 1` where the Mac
saves 0, and for **Hamburg and Tokyo** the Mac stores `city_score = 500` where the Atari stores 0.

So: the same source cities, snapshotted a moment apart in a running simulation.

## What each package contains

| | Atari ST, 1990 | Macintosh, "Classic" 1.5 |
|---|---|---|
| the game | `SIMCITY.PRG`, **252 KB** | `Sim City Classic`, 295 KB data + **2.0 MB resources** |
| interface | GEM — menus, windows, and *Desk Accessory* slots in the menu bar | native Mac, 130 `PICT` and 20 `snd ` resources |
| sound | David Whittaker's YM2149 driver, inside the 252 KB | QuickTime music (`Song00`, `Song01`) and a **2.7 MB intro movie** |
| graphics sets | — | **six**: Ancient Asia, Medieval, Wild West, Future USA, Future Europe, Moon Colony — 700–800 KB *each*, every one larger than the whole Atari game |
| terrain editor | — | a separate 2.3 MB application |
| documentation | printed manual (the copy-protection lookup lives in it) | 70 KB user manual, media doc, online help engine |
| cities | 8 scenarios | the same 8 scenarios plus 17 sample cities |
| whole package | one 720 K floppy | ~15 MB unpacked |

## Engine lineage

Same design, separate builds. The Atari's `tile_anim_next` table does not appear verbatim anywhere
in the Mac binary, and the two share only five strings over ten characters — the Atari's resource
file is mostly GEM menus, which the Mac has no use for.

What they *do* share is the data model: the same record, the same 120×100 map with the same tile
numbering (the traffic-overlay offsets of +16 and +80 line up exactly), the same six history series,
the same scalars at the same offsets. Two ports compiled from the same Micropolis source for two
68000 machines, and the save files stayed compatible enough that a header is all that separates
them.
