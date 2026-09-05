/* osbind.c - the OS / libc / FFP glue layer for the RUNNABLE build.
 *
 * The reconstruction declares (in simcity.h) and calls a thin layer of routines that the
 * original got from the Atari OS, the Sozobon C library, or short hand-written helpers, but
 * that Track B never re-implemented as C - so they are undefined at link time.  This module
 * defines them so a full SIMCITY.PRG links.  It is part of the runnable track only; it changes
 * nothing about the byte-exact analysis (verify_asm still checks the originals).
 *
 * Three kinds live here:
 *   1. OS-trap wrappers - osbind.h provides these ONLY as call-site macros (`#define Physbase()
 *      xbios(2)`), so code that takes their ADDRESS (a trap/handler table) emits an undefined
 *      `_Physbase`.  We #undef the macro and give it a real body routed through the dLibs
 *      gemdos/bios/xbios dispatchers.  These are correct.
 *   2. tiny libc + FFP - abs / memsetw / dos_* / get_cwd / fp_itof / fp_ftoi.  Correct.
 *   3. bring-up APPROXIMATIONS, flagged BRINGUP: `srand` (a game RNG) and the `lzss_*` city-file
 *      codec.  Real bodies still need reconstructing from Ghidra (addresses noted); until then
 *      the binary links and boots but city load/save and that RNG are not yet faithful.
 *
 * Sozobon C is K&R: int is 16-bit, empty () prototypes, `RET f(a) TYPE a; {…}` definitions,
 * declarations before statements.  See docs/RUNNABLE-BUILD.md.
 */
#include "../include/simcity.h"

/* the dLibs variadic trap dispatchers (osbind.h routes the mnemonics through these) */
extern long gemdos();
extern long xbios();

/* ---- 1. OS-trap wrappers (real functions for the address-taken mnemonics) ------------- */
/* osbind.h defines these as macros; drop the macro so the name becomes a real symbol. */
#undef Physbase

/* Physbase is the only real function here.  simcity.h #undefs just that one, because K&R
   gives a macro call a 16-bit int return and that truncated the 32-bit screen base; every
   other trap expands through osbind.h's macro at the call site to xbios()/gemdos(), which is
   what the shipped binary does - it has no wrapper for any of them.  Ten wrappers that
   nothing called were removed with the toolchain fix that made those macros expand. */
long Physbase() { return xbios(2); }

/* ---- 2a. GEMDOS file helpers the reconstruction calls (dos_open @0x311bc, etc.) ------- */

/* ---- 2b. tiny libc helpers ------------------------------------------------------------ */

/* memsetw @0x31b16 is hand-written assembly - src/asm/mem.s.  It has no frame at all
   while still reading its arguments off sp, and fills a long at a time with the odd
   leading word taken from the carry out of the count's halving shift. */

/* ---- 2c. FFP (Motorola Fast Floating Point) ------------------------------------------ *
 * No wrappers here: the original has none.  Its fp_* functions ARE the Sozobon library
 * routines from LIBM.A (fpcmp.o, fpconv.o, fpdiv.o, fpadd.o, fpmul.o), which link.sh
 * links, so callers name the library entry points directly. */
/* (simcity.h declares the entry points.) */

/* Note: the Atari lowmem / ST-hardware globals (nvbls 0x454, _vblqueue 0x456, conterm 0x484,
 * vid_sync_mode 0xFF820A) are absolute-address MACROS in simcity.h, so their C accesses compile
 * to direct absolute loads/stores at the real addresses - no symbol to define here. */

/* (Reconstructed elsewhere, no longer bring-up stubs:
 *   - srand(x) -> mix_rand_sim() directly in zones.c / bridge.c (byte-exact rng.s).
 *   - the lzss_* city-file codec is now a faithful reconstruction in cityfile.c.) */
