# =============================================================================
#  Makefile - SimCity for the Atari ST  (Track B reconstruction)
#
#  Two independent toolchains, because the two halves of the reconstruction are
#  verified in different ways:
#
#   * C modules      - compiled with **Sozobon C** (the compiler the original was
#                      built with: int = 16-bit, FFP floats).  Sozobon is an m68k
#                      program; `make check` runs it on the host under the ROM-free
#                      68000 emulator in tools/stemu (no Hatari), and fails if the
#                      compile-check is not clean.  (tools/hatari/ is the slow fallback.)
#
#   * asm modules    - hand-written 68000 assembly, reconstructed BYTE-EXACT against
#                      the original SIMCITY.PRG.  They are assembled on the host with
#                      **m68k-elf-as** (GNU as, Motorola mode) at each routine's real
#                      load address and the machine code is compared to the shipped
#                      bytes by recon/verify_asm.py (`make verify-asm`).
#
#  NOTE on linking a fresh SIMCITY.PRG: not wired up.  Sozobon hcc emits Sozobon
#  object format and m68k-elf-as emits ELF - the two cannot be linked together, and
#  the asm listings are position-dependent (absolute addressing + cross-routine short
#  branches), so they only assemble correctly at their real addresses via verify-asm,
#  not as relocatable .o.  The reconstruction's guarantee is the byte-exact match,
#  not a re-link.  `make all` documents the intended Sozobon link but does not run.
# =============================================================================

# ---- host toolchain ----------------------------------------------------------
# GNU m68k tools assemble/verify the asm modules.  Plain '=' (not '?='): make predefines
# AS=as / LD=ld and '?=' would not override those built-ins; a command-line 'make AS=...'
# still wins over a plain '='.  (No trailing comment on these lines: make would keep the
# spaces before '#' as part of the value.)
AS      = m68k-elf-as
LD      = m68k-elf-ld
PY      ?= python3
RM      ?= rm -f

# ---- Sozobon C toolchain (runs under Hatari - see tools/hatari/) --------------
HCC     ?= hcc                  # Sozobon C driver: .c -> .o  (cpp -> top -> jas)
SOZO    = tools/sozobon

# ---- directories -------------------------------------------------------------
SRC     = src
ASMDIR  = $(SRC)/asm
INCDIR  = include

# ---- flags -------------------------------------------------------------------
ASFLAGS ?= -m68000
# -f : FFP (Motorola Fast Floating Point).  -A : GEMFAST variadic-AES hack.
export INCLUDE = $(INCDIR)
CFLAGS  ?= -f -A -I$(INCDIR)

# ---- reconstructed C modules (the band files 00_/10_/20_/30_ are raw Ghidra
#      pseudo-C and are intentionally NOT built) --------------------------------
CMODULES = \
	boot bridge budget_dialog build city_dialogs cityfile dialog disasters \
	frontend rect viewbox \
	edit_window eval evaluation fileutil finance format graphs history map_view \
	map_window mapscan menu messages notice objtree overlays problems protection \
	rci scheduler sim_init sound special_zones spritedraw sprites terraform \
	traffic window window_events zone_build zones \
	crt0data blitmask tileanim minimask linecol \
	toolart \
	data_bss data_art             # data.c is split SEVEN ways: it was a catch-all our re-split
	                              # created, and its contents are seven separate objects in the
	                              # shipped binary - see docs/BYTE-IDENTICAL-LINK.md

CSRC = $(addprefix $(SRC)/, $(addsuffix .c, $(CMODULES)))
COBJ = $(CSRC:.c=.o)

# ---- hand-written assembly modules (byte-exact; verified by verify_asm.py) ----
ASRC = $(ASMDIR)/connect.s $(ASMDIR)/ffp.s $(ASMDIR)/geom.s $(ASMDIR)/gfxio.s $(ASMDIR)/mem.s \
       $(ASMDIR)/libc.s $(ASMDIR)/libgem.s \
       $(ASMDIR)/mouse.s $(ASMDIR)/power.s $(ASMDIR)/render.s $(ASMDIR)/rng.s \
       $(ASMDIR)/sched.s $(ASMDIR)/sound.s

PRG = SIMCITY.PRG

# ---- rules -------------------------------------------------------------------
.PHONY: all check verify-asm verify-relocs asm functions architecture datamodel docs link clean

# Default: run the asm byte-exact verification (the one build step that runs on the host).
asm: verify-asm

# Assemble each asm routine at its real load address with m68k-elf-as and compare the
# machine code byte-for-byte to the original binary (needs GhidraMCP at 127.0.0.1:8089).
verify-asm:
	AS="$(AS)" LD="$(LD)" $(PY) recon/verify_asm.py $(ASRC)

# Compile-check the C modules.  hcc is an m68k program; tools/stemu runs it on the host
# via a ROM-free 68000 emulator (no Hatari), and exits non-zero if the build is not clean.
check:
	tools/stemu/build.sh

# Check that the reconstruction REFERENCES the same addresses the original does.  The
# per-function measure masks every relocated field - each call target and global reference,
# ~17600 bytes of TEXT - so a function can be byte-identical there and still read the wrong
# variable.  Needs a built object dir and its DUMP_ALL score file.
#   make verify-relocs [OBJDIR=<objdir>] [PFDUMP=<DUMP_ALL score file>]
# Defaults to where `make link` leaves its objects, so it needs no arguments after a build.
OBJDIR  ?= build/link/c
PFDUMP  ?=
verify-relocs:
	@test -n "$(OBJDIR)" || { echo "verify-relocs: set OBJDIR=<dir of compiled .o> (and optionally PFDUMP=<DUMP_ALL=1 measure_hsc_match output>)"; exit 1; }
	$(PY) recon/verify_relocs.py $(OBJDIR) $(PFDUMP)

# Regenerate the generated docs from recon/ghidra_export.json (+ the source tree).
# Run `python3 recon/export_ghidra.py` first to refresh the export from the live Ghidra DB.
functions:
	$(PY) recon/gen_functions.py
architecture:
	$(PY) recon/gen_architecture.py
datamodel:
	$(PY) recon/gen_datamodel.py
docs: functions architecture datamodel

# EXPERIMENTAL: compile+assemble the C/data modules to Sozobon .o and attempt a link into
# a SIMCITY.PRG (dLibs crt0 + libraries) under stemu.  This is the REAL link - hcc, top123,
# jas and Sozobon ld - and it reproduces the shipped binary byte for byte; it says so itself,
# on the "vs shipped" line of its summary.  docs/BYTE-IDENTICAL-LINK.md is the record of what
# that took, docs/RUNNABLE-BUILD.md of getting it to run.
link:
	tools/stemu/link.sh

# Every symbol src/asm/*.s references must be DEFINED by the tree under exactly that name.
# Sozobon truncates to 8 chars, so a name the C spells differently binds to whatever shares the
# prefix and the link is silently wrong - that is how the LZSS codec came to read and write
# g_lzss_src for all seven of its state variables.
verify-asm-syms:
	$(PY) recon/check_asm_symbols.py

# Round-trip every instruction form in src/asm through BOTH assemblers and compare the
# machine code.  JAS mis-assembles some instructions with no diagnostic (btst/bset #n,dR took
# a long immediate; movep dropped its displacement word and swapped the register fields), and
# both times the only symptom was a size difference in the linked image - by which point the
# whole instruction stream after them was decoding as something else.  Needs `make link` once
# (for the JAS drive) and m68k-elf-as/nm/objcopy.
verify-jas:
	$(PY) recon/jas_roundtrip.py

# Reproduce SIMCITY.PRG byte for byte.  Uses `make link`'s object directory - the C objects
# out of the same HSC toolchain - and takes the hand-asm from src/asm/*.s via m68k-elf-as, so
# the drive must NOT contain a jas-assembled ASMJAS.O (link.sh writes ASMJAS.JO for exactly
# that reason).  Exits non-zero unless the output is identical to the shipped binary.
prg: link
	$(PY) recon/build_prg.py build/link/c -o build/SIMCITY.PRG
	@cmp build/SIMCITY.PRG simcity/SIMCITY.PRG && echo "  build/SIMCITY.PRG is byte-identical to simcity/SIMCITY.PRG"

# The whole gate, in the order that fails fastest: does the C compile, is the hand-asm still
# byte-exact, does the link reproduce the shipped binary, does the placement agree with it.
# `prg` depends on `link`, so this runs the toolchain once.
# verify-jas and verify-relocs come after prg because both need `make link` to have run:
# one reads the jas drive, the other the object directory it leaves behind.
all: check verify-asm verify-asm-syms prg verify-jas verify-relocs
	@echo "all: green - the reconstruction rebuilds SIMCITY.PRG byte for byte."

clean:
	$(RM) $(COBJ) $(PRG)
