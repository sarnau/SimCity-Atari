# =============================================================================
#  Makefile - SimCity for the Atari ST  (Track B reconstruction)
#
#  Builds SIMCITY.PRG from the hand-reconstructed C + asm with **Sozobon C**
#  (the compiler the original was built with: int = 16-bit, FFP floats) and
#  dLibs 1.2 / FPLIB 2.0 / GEMFAST 1.2 linked from the matched toolchain in
#  tools/sozobon (the verified Disk Release - see tools/README.md).
#
#  The toolchain run is deferred - Sozobon is not yet wired up on this host
#  (the 64-bit host port of megacoder/sozobon is unreliable; the intended path
#  is the real m68k Sozobon under Hatari).  Point the toolchain variables below
#  at your Sozobon install, then `make` (or `make check` for a compile-only run).
#
#  IMPORTANT dialect note: the reconstruction is written in ANSI-ish C (`(void)`
#  prototypes, `typedef enum`, long identifiers > 12 chars).  Verify these are
#  accepted by your Sozobon build; older Sozobon truncates identifiers to 12
#  chars (NMSIZE) and predates some ANSI syntax.
# =============================================================================

# ---- toolchain (override on the command line: `make HCC=/path/to/hcc`) -------
HCC     ?= hcc                 # Sozobon C driver: .c -> .o  (cpp -> top -> jas)
AS      ?= jas                 # Sozobon assembler: .s -> .o
LD      ?= aln                 # linker -> GEMDOS .PRG
RM      ?= rm -f

# ---- directories -------------------------------------------------------------
SRC     = src
ASMDIR  = $(SRC)/asm
INCDIR  = include
# The verified, SimCity-matched Sozobon "Disk Release" toolchain (see tools/README.md).
SOZO    = tools/sozobon

# ---- flags -------------------------------------------------------------------
# -f : FFP (Motorola Fast Floating Point), as in the original build.
# -A : GEMFAST "aes hack" for the variadic AES wrapper calls.
# Sozobon resolves quoted #includes via the INCLUDE env var, so we export it.
export INCLUDE = $(INCDIR)
CFLAGS  ?= -f -A -I$(INCDIR)
ASFLAGS ?= -u -l
LDFLAGS ?=

# ---- reconstructed C modules (the band files 00_/10_/20_/30_ are raw Ghidra
#      pseudo-C and are intentionally NOT built) --------------------------------
CMODULES = \
	boot bridge budget_dialog build city_dialogs cityfile dialog disasters \
	edit_window eval evaluation finance format graphs history map_view \
	map_window mapscan menu messages notice objtree overlays problems protection \
	rci render scheduler sim_init sound special_zones sprites terraform \
	tiles traffic window window_events zone_build zones \
	data data_bss data_art data_gaps        # extracted DATA/BSS segment (recon/gen_data*.py)

CSRC = $(addprefix $(SRC)/, $(addsuffix .c, $(CMODULES)))
COBJ = $(CSRC:.c=.o)

# ---- hand-written assembly modules ------------------------------------------
ASRC = $(ASMDIR)/connect.s $(ASMDIR)/geom.s $(ASMDIR)/sound.s $(ASMDIR)/render.s
AOBJ = $(ASRC:.s=.o)

# ---- libraries (from the matched Sozobon Disk Release under tools/sozobon) ----
#   CRT0 : dLibs 1.2 startup object (DSTART.O) - _start + the gemdos/bios/xbios gates
#   LIBS : dLibs libc + FPLIB (FFP, LIBM.A) + GEMFAST 1.2 AES + VDI archives
CRT0 ?= $(SOZO)/LIB/DSTART.O
LIBS ?= $(SOZO)/LIB/DLIBS.A $(SOZO)/LIB/LIBM.A \
        $(SOZO)/GEMFST12/LIB/AESFAST.A $(SOZO)/GEMFST12/LIB/VDIFAST.A

PRG = SIMCITY.PRG

# ---- rules -------------------------------------------------------------------
.PHONY: all check clean
.SUFFIXES: .c .s .o

all: $(PRG)

$(PRG): $(CRT0) $(COBJ) $(AOBJ) $(LIBS)
	$(LD) $(LDFLAGS) -o $@ $(CRT0) $(COBJ) $(AOBJ) $(LIBS)

# Compile-only: verify every reconstructed module compiles under Sozobon.
# This is the "does it compile" test (no link, so the libraries aren't needed).
check: $(COBJ)
	@echo "OK: all $(words $(COBJ)) reconstructed C modules compiled."

$(SRC)/%.o: $(SRC)/%.c
	$(HCC) $(CFLAGS) -c $< -o $@

$(ASMDIR)/%.o: $(ASMDIR)/%.s
	$(AS) $(ASFLAGS) $< -o $@

clean:
	$(RM) $(COBJ) $(AOBJ) $(PRG)
