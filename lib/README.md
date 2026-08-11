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

## Layout expected by the Makefile
```
lib/
  crt0.o        # dLibs DSTART.S assembled  (or built from src by a lib/Makefile)
  dlibs.a       # dLibs libc archive
  fplib.a       # FPLIB FFP archive
  gemfast.a     # GEMFAST AES/VDI archive
  dlibs/        # original dLibs 1.2 source (if building from source)
  fplib/        # original FPLIB 2.0 source
  gemfast/      # original GEMFAST 1.2 source
```

Override the paths on the Make command line if you keep the libraries
elsewhere: `make CRT0=… LIBS="…"`.

## Status: sources not yet imported
The original sources were not on this machine when `lib/` was scaffolded
(the FAT12 disk holding `DLIBS.SRC/` was unmounted).  Drop the three library
source trees / archives in here to finish the link step.
