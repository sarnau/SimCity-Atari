# lib/ — imported libraries (original sources, NOT reconstructed)

SimCity for the Atari ST was built with **Sozobon C** linked against three
public-domain libraries.  These are imported here from their **original
sources** (per the reconstruction plan they are replaced verbatim, not
reverse-engineered).  The `Makefile` links against the products below.

| Library | Author / version | Provides | Product |
|---|---|---|---|
| **dLibs** | Dale Schumacher, **1.2** | crt0 startup (`DSTART.S`: `_start`, the `gemdos`/`bios`/`xbios`/`bdos` trap gates, `__main`, stack guard) + libc (`strcpy`/`strncpy`/`strcat`/`strlen`/`strupr`/`strrchr`, `memset`/`memcpy`, the 68000 long-math `ldiv`/`lmul`/`lrem`/`ldivu`/…, `Rand`/`srand`, file/dos I/O) | `crt0.o`, `dlibs.a` |
| **FPLIB** | David Brooks, **2.0** | Motorola **FFP** fast-floating-point: `fp_add`/`fp_sub`/`fp_mul`/`fp_div`/`fp_cmp`/`fp_itof`/`fp_ftoi`/`fp_neg` (used by the RCI demand + finance math) | `fplib.a` |
| **GEMFAST** | Ian Lepore, **1.2** | AES/VDI bindings: `appl_*`, `menu_*`, `objc_*`, `form_*`, `wind_*`, `graf_*`, `rsrc_*`, `evnt_*`, `fsel_*`, and the VDI `v_*`/`vs*_*`/`vst_*`/`vq*_*` wrappers, dispatching through `aes_call` / `vdi_ctrl` | `gemfast.a` |

## Imported layout (source + prebuilt archives)
Imported verbatim from **`github.com/ggnkua/Atari_ST_Sources`** @ commit
`0c46ae03179998ecc7932ef567ea67fb867ef4b4`:

```
lib/
  dlibs/          C/Dale Schumacher/DLIBS12
    DSTART.O        <- crt0            (Makefile CRT0)
    DLIBS.A         <- libc archive    (Makefile LIBS)
    DLIBSRC/        full .C/.S source
    H/ SYS_H/       headers
  fplib/          C/David Brooks/FPLIB20
    LIBM.A          <- FFP archive     (Makefile LIBS)
    FPADD.S FPMUL.S FPDIV.S FPCMP.S …  source ; FPLIB.H MATH.H
  gemfast/        C/Ian Lepore/GEMFST12
    LIB/AESFAST.A   <- AES archive     (Makefile LIBS)
    LIB/VDIFAST.A   <- VDI archive     (Makefile LIBS)
    LIB/GEMFAST.H   header
    SOURCE/ SAMPLE/ source + examples
```

The Makefile links `DSTART.O + DLIBS.A + LIBM.A + AESFAST.A + VDIFAST.A`.
The reconstruction declares all library functions itself (in `include/simcity.h`),
so the library **headers** are reference-only; only the archives are linked.
Override paths with `make CRT0=… LIBS="…"` if you relocate them.

## Note
These are the prebuilt Atari/Sozobon m68k `.O`/`.A` products plus their original
source — they link with the Sozobon/Atari linker for the Atari target (not a host
compiler).  Rebuild from source with a `lib/Makefile` if you need to reassemble them.
