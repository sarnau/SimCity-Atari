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
#undef Setpallete
#undef Setcolor
#undef Keytbl
#undef Random
#undef Kbrate
#undef Super
#undef Fopen
#undef Fclose
#undef Fread
#undef Fwrite

long Physbase() { return xbios(2); }
long Random()   { return xbios(17); }
long Setpallete(ptr) short *ptr; { return xbios(6, ptr); }   /* Atari's classic misspelling */
long Setcolor(num, mix) short num; short mix; { return xbios(7, num, mix); }
long Keytbl(n, s, c) char *n; char *s; char *c; { return xbios(16, n, s, c); }
long Kbrate(d, r) short d; short r; { return xbios(35, d, r); }
long Super(p) char *p; { return gemdos(0x20, p); }
long Fopen(fn, mode) char *fn; short mode; { return gemdos(0x3D, fn, mode); }
long Fclose(h) short h; { return gemdos(0x3E, h); }
long Fread(h, cnt, buf) short h; long cnt; char *buf; { return gemdos(0x3F, h, cnt, buf); }
long Fwrite(h, cnt, buf) short h; long cnt; char *buf; { return gemdos(0x40, h, cnt, buf); }

/* ---- 2a. GEMDOS file helpers the reconstruction calls (dos_open @0x311bc, etc.) ------- */
short dos_open(name) char *name; { return (short)gemdos(0x3D, name, 0); }   /* Fopen read  */
short dos_create(name) char *name; { return (short)gemdos(0x3C, name, 0); } /* Fcreate     */
/* "X:\<path>\" for the current drive and directory. */
void get_cwd(buf)
register char *buf;                                                         /* a3 */
{
    buf[0] = 'A' + (short)gemdos(0x19);                                     /* Dgetdrv */
    buf[1] = ':';
    gemdos(0x47, &buf[2], 0);                                               /* Dgetpath cur */
    strcat(buf, "\\");
}

/* ---- 2b. tiny libc helpers ------------------------------------------------------------ */

/* memsetw(dst, val, nwords): fill nwords 16-bit words - the word analogue of memset. */
void memsetw(dst, val, nwords) short *dst; short val; short nwords; {
    short i;
    for (i = 0; i < nwords; i++)
        dst[i] = val;
}

/* ---- 2c. FFP (Motorola Fast Floating Point) int<->float, via LIBM.A's fpltof/fpftol --- */
extern long fpltof();   /* long  -> FFP */
extern long  fpftol();   /* FFP   -> long */

long fp_itof(x) long x; { return fpltof(x); }
int  fp_cmp(a, b) long a, b; { return fpcmp(a, b); }
long fp_ftoi(f) long f;  { return fpftol(f); }
long fp_div(a, b) long a, b; { return fpdiv(a, b); }
long fp_sub(a, b) long a, b; { return fpsub(a, b); }
long fp_add(a, b) long a, b; { return fpadd(a, b); }
long fp_mul(a, b) long a, b; { return fpmul(a, b); }

/* Note: the Atari lowmem / ST-hardware globals (nvbls 0x454, _vblqueue 0x456, conterm 0x484,
 * vid_sync_mode 0xFF820A) are absolute-address MACROS in simcity.h, so their C accesses compile
 * to direct absolute loads/stores at the real addresses - no symbol to define here. */

/* (Reconstructed elsewhere, no longer bring-up stubs:
 *   - srand(x) -> mix_rand_sim() directly in zones.c / bridge.c (byte-exact rng.s).
 *   - the lzss_* city-file codec is now a faithful reconstruction in cityfile.c.) */
