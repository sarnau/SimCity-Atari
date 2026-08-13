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
void get_cwd(buf) char *buf; { gemdos(0x47, buf, 0); }                      /* Dgetpath cur */

/* ---- 2b. tiny libc helpers ------------------------------------------------------------ */
short abs(x) short x; { return x < 0 ? -x : x; }

/* memsetw(dst, val, nwords): fill nwords 16-bit words - the word analogue of memset. */
void memsetw(dst, val, nwords) short *dst; short val; short nwords; {
    short i;
    for (i = 0; i < nwords; i++)
        dst[i] = val;
}

/* ---- 2c. FFP (Motorola Fast Floating Point) int<->float, via LIBM.A's fpltof/fpftol --- */
extern float fpltof();   /* long  -> FFP */
extern long  fpftol();   /* FFP   -> long */

float fp_itof(x) short x; { return fpltof((long)x); }
long  fp_ftoi(f) float f; { return fpftol(f); }

/* ---- 2d. Atari lowmem / ST-hardware globals (simcity.h declares them extern at a fixed
 *      address).  BRINGUP: defined here as ordinary RAM so the link resolves.  For a faithful
 *      run they must ALIAS their real addresses (nvbls 0x454, _vblqueue 0x456, conterm 0x484,
 *      vid_sync_mode 0xFF820A) - JAS rejects the absolute-equate form, so that aliasing is a
 *      follow-up (a start-up copy-in, or an ld that supports absolute symbols). */
short nvbls;
void *_vblqueue;
byte conterm;
byte vid_sync_mode;

/* ---- 3. BRING-UP APPROXIMATIONS (link + boot only; not yet faithful) ------------------ */

/* srand @0x3d3e4-ish: a game RNG that folds its argument into a shared seed and returns the
 * next value (see the notes in zones.c / bridge.c).  BRINGUP: additive placeholder - the real
 * update still needs reconstructing so growth/traffic randomness matches the original. */
static long g_srand_seed;
short srand(x) short x; {
    g_srand_seed = g_srand_seed * 1103515245L + (long)(unsigned short)x + 12345L;
    return (short)(g_srand_seed >> 8);
}

/* lzss_decompress_init @0x40662 / lzss_decompress @0x406a2: the city-file LZSS codec.
 * BRINGUP: stubs so the binary links; city load/save is inert until these are reconstructed. */
void lzss_decompress_init(src, mode) char *src; short mode; { }
long lzss_decompress(dst, len) char *dst; short len; { return 0L; }
