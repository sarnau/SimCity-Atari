# recon/ — the tools behind the byte-identical rebuild

Everything that measures, generates, builds or verifies the reconstruction. `src/` and `include/`
are the product; this directory is how they were arrived at and how they are kept honest.

**Nothing here needs Ghidra running** except the three scripts that talk to it. The rest read
`recon/ghidra_export.json` — a dump of the database — and compute their reference bytes from
`simcity/SIMCITY.PRG` itself. See [../docs/VERIFICATION.md](../docs/VERIFICATION.md) for the gate
and [../docs/BYTE-IDENTICAL-LINK.md](../docs/BYTE-IDENTICAL-LINK.md) for what it took.

## Ghidra ↔ the snapshot

| | |
|---|---|
| `export_ghidra.py` | dump the database to `ghidra_export.json` (516 functions, 855 globals, 54 enums, 29 structs). Re-decompiles everything, so it takes a few minutes |
| `reapply_plates.py` | push the other way: a plate comment corrected in the snapshot while Ghidra was closed. Reads `pending_plates.json`, applies, verifies, clears what it confirms |
| `ghidra_apply_names.py`, `ghidra_apply_types.py` | apply pending renames / types, labels and findings to the database (`--check` to dry-run) |

The snapshot's `plate` field is the comment **as the decompiler renders it**, `/* */` included, while
Ghidra stores the bare body — `reapply_plates.py` strips the markers, sends flowing text, and fails
the read-back if a marker survives. Probe the API from Python, not `curl`.

## Generating the reconstruction

| | |
|---|---|
| `gen_source.py` | the original first pass: export → headers + band files. Superseded by the hand-written modules, kept because the headers still regenerate from it |
| `gen_data.py`, `gen_data_art.py` | the DATA/BSS segments as C initialisers — numbers and pointers, then the artwork/RSC structs |
| `gen_sound.py` | the sound driver as a byte-exact `dc.b` region |
| `split_data.py` | carve oversized arrays out of `data.c`; LD rejects an object over ~270 KB |
| `kr_convert.py`, `gen_atari_build.py` | K&R conversion, and the flat 8.3 GEMDOS build tree the period tools need |
| `gen_unique_names.py`, `mangle_syms.py`, `map_functions.py` | unique ≤8-char names for DRI symbols, and the map back to the readable ones |
| `annotate_registers.py`, `extract_reg_targets.py`, `tag_register_hints.py`, `hillclimb_registers.py` | `register` declarations: recover them from the original's prologues, tag them for the optimiser, then search per function for the set that matches best |
| `reorder_functions.py`, `reorder_by_addr.py`, `fix_module_membership.py` | put functions in the original's order and the original's module — both are visible in the binary, and both change the output |
| `find_movable_globals.py`, `plan_data_move.py`, `move_data_defs.py`, `data_layout.py`, `check_data_order.py` | which module owns a global, and moving it there — where a global is declared decides its address |

## The assembly pipeline

| | |
|---|---|
| `ghidra_to_gas.py` | Ghidra disassembly → GNU-as Motorola syntax, with the `C_NO_LINK` allowlist |
| `gnuas_to_jas.py` | `src/asm/*.s` → Sozobon `jas`, including the workarounds for the two instructions `jas` mis-assembles |
| `verify_asm.py` | assemble each routine at its real address and diff against the shipped binary — 116 routines, 13 modules (`make verify-asm`) |
| `check_asm_symbols.py` | every symbol the asm names must be defined under exactly that name (`make verify-asm-syms`) |
| `jas_roundtrip.py` | every instruction form through both assemblers, compared (`make verify-jas`) |
| `find_asm_functions.py` | which original functions are hand-written asm, by instructions no compiler emits |

**A missing `link.w A6` does not mean assembly.** Sozobon omits the frame for a void/no-argument
function, a leaf that reads its arguments SP-relative, and a function whose only locals are register
variables. Those are C. The genuine asm is the sound driver, the `connect_tile` subsystem, the
blitters and the context-switch capture.

## Building and comparing

| | |
|---|---|
| `build_image.py`, `build_prg.py` | lay each object's bytes at its original address and resolve the fixups — `make prg`, the placement route |
| `check_prg.py` | validate the GEMDOS container: header, segments, relocation table |
| `verify_relocs.py` | every reference resolves to the address the original's does (`make verify-relocs`) |
| `write_link_map.py` → `link_map.txt` | LD's own load map, committed — 58 objects in link order, with the full names LD truncates. `docs/ARCHITECTURE.md`'s object table is generated from it, which is why that document regenerates on a clean checkout |
| `extract_lib.py`, `lib_members.py`, `check_module_split.py` | pull archive members out so each can be placed at its own address; work out which member a module drags in, and which functions share an object |
| `measure_c_match.py`, `measure_hsc_match.py` | how much of the compiled C is byte-identical, with relocated fields masked |
| `stx_extract.py` | pull the files out of a Pasti/STX floppy dump — reassembles the sectors, walks FAT12, and with `--compare simcity` diffs each file against the repo's copy. How the US (Maxis) disk was confirmed to carry the same `SIMCITY.PRG` |

## Diagnosing a divergence

`analyze_divergence.py` and `classify_divergence.py` categorise what differs;
`compare_prologues.py` / `compare_epilogues.py` / `compare_return_pos.py` compare frame shape and
return placement — the prologue comparison was the highest-yield diagnostic of the whole effort;
`find_sign_sites.py` finds signedness mismatches; `check_codegen.py` catches semantic damage from a
linkage-only refactor; `fix_dbf_copies.py` rewrites an optimiser's unrolled struct copies.

## Documentation and runtime

| | |
|---|---|
| `gen_architecture.py`, `gen_functions.py`, `gen_datamodel.py` | `make docs` — ARCHITECTURE, FUNCTIONS, DATA-MODEL |
| `oscalls.py` | which OS calls a `.TTP` makes; the scan behind `docs/sozobon-oscalls.md` and the specification `tools/stemu` implements |
| `gen_inject.py`, `mapcrash.py` | drive the game past an input wait under Hatari, and map a crash PC back to a function |

## Data files

`ghidra_export.json` (the snapshot) · `link_map.txt` (LD's load map) · `asm_objects.json` (the 14
asm objects and their addresses) · `name_map.json` (readable ↔ 8-char) · `data_symbols.json` ·
`pending_plates.json` (usually empty) · `data_deferred.txt`.

## Library provenance

The link pulls 25 archive members, 24 of them byte-identical to what the game shipped. Each
attribution below is from the distribution's own documents, which are in `tools/sozobon/` — not
from the web:

- **crt0, string/mem and long-math — dLibs v1.2, by Dale Schumacher** (`tools/sozobon/LIB/DLIBS.A`).
  The binary carries its `dLibs v1.2` banner at file offset `0x13c`, and `DOC/DLIBS12.TXT` carries
  his name and address.
- **FFP floating point — two people's work in one archive** (`tools/sozobon/LIB/LIBM.A`). The
  arithmetic members (`fpadd.o`, `fpmul.o`, `fpdiv.o`, `fpcmp.o`) are **David Brooks's FPLIB 2.0** —
  the Disk Release `README` credits "two other libraries contributed by David Brooks and Ian
  Lepore", and `DOC/REL12.TXT` lists "Improved floating point support (c/o David Brooks)". The four
  int↔float conversions in `fpconv.o` are **Sozobon's own FFP runtime, Johann Ruegg's**, which FPLIB
  was built on top of. That split is why `fpconv.o` is the one member the tree does not take: its
  copy here is a different revision, so `src/asm/ffp.s` supplies those four routines as object
  ASM14.
- **AES/VDI bindings — GEMFAST 1.3, by Ian Lepore** (`tools/sozobon/GEMFST13`), whose own
  `README.DOC` reads "GEMFAST AES & VDI Bindings — Public Domain Libraries by Ian Lepore". 1.2 is in
  the tree too and is *not* the one the game used: its members are a different size.

The compiler itself is Tony Andrews, Johann Ruegg and Joe Treat's; the fork the game was built with
is Lepore's again (`tools/hsc`), which makes him the author of two of the four pieces this binary is
made of.

These are placed, not reconstructed — each member extracted and listed at its own address.
