/* stemu.h - shared state for the Sozobon-toolchain 68000 emulator. */
#ifndef STEMU_H
#define STEMU_H

#include "m68k.h"

#include <setjmp.h>
#include <stdio.h>

/* GEMDOS handle table.  This is OUR limit, not TOS's and not LD's: Sozobon LD opens every
   object in the response file and keeps it open, so linking N objects needs N+ handles.  At 64
   (58 usable above FIRST_FILE_HANDLE) the link died with "Cant open <name>" on the 58th entry
   as soon as the hand-asm went out as thirteen objects instead of one. */
#define MAX_HANDLES 256
#define MAX_DRIVES 26
#define PATHMAX 1024
#define FIRST_FILE_HANDLE 6

/* GEMDOS error codes */
#define E_OK 0
#define EINVFN (-32)
#define EFILNF (-33)
#define EPTHNF (-34)
#define ENHNDL (-35)
#define EACCDN (-36)
#define EIHNDL (-37)
#define ENSMEM (-39)
#define ERANGE_ (-64)
#define EPLFMT (-66)

typedef struct {
    int used;
    FILE *fp;
    void *owner; /* owning Proc, so Pterm can close like real TOS does */
    char path[PATHMAX];
} Handle;

/* One entry per Fsfirst search, keyed by the DTA address in emulated memory. */
typedef struct DtaSearch {
    uint32_t dta;
    char dir[PATHMAX];  /* host directory being scanned */
    char pat[16];       /* 8.3 pattern, uppercased */
    int attr;
    char (*names)[16];  /* matching GEMDOS names */
    int count, pos;
    struct DtaSearch *next;
} DtaSearch;

typedef struct Block {
    uint32_t start, size;
    int free;
    void *owner; /* owning Proc, so Pterm can reclaim like real TOS does */
    struct Block *next;
} Block;

typedef struct Proc {
    uint32_t basepage;
    uint32_t tpa_start, tpa_size;
    jmp_buf jb;
    int exit_code;
    struct Proc *parent;
} Proc;

typedef struct Machine {
    M68K cpu;
    uint8_t *ram;
    uint32_t ramsize;

    Block *blocks;
    uint32_t tpa_start, tpa_end;

    char *drive_root[MAX_DRIVES]; /* NULL = not mapped */
    char cur_path[MAX_DRIVES][PATHMAX];
    int cur_drive;

    Handle handles[MAX_HANDLES];
    DtaSearch *searches;

    uint32_t dta;
    Proc *cur;
    int verbose;
    int trace;
    int raw_console; /* -E: emit VT52 escapes instead of filtering them */
    int vt52;        /* VT52 filter state (see con_putc) */
} Machine;

/* heap.c */
void heap_init(Machine *m, uint32_t start, uint32_t end);
uint32_t heap_alloc(Machine *m, uint32_t size);
uint32_t heap_alloc_largest(Machine *m, uint32_t *size_out);
uint32_t heap_largest(Machine *m);
int heap_free(Machine *m, uint32_t addr);
int heap_shrink(Machine *m, uint32_t addr, uint32_t newsize);
void heap_free_owner(Machine *m, void *owner);

/* fs.c */
int fs_resolve(Machine *m, const char *gpath, char *out, size_t outsz, int for_create);
int fs_new_handle(Machine *m);
DtaSearch *fs_search_find(Machine *m, uint32_t dta);
void fs_search_drop(Machine *m, uint32_t dta);
int fs_fsfirst(Machine *m, const char *gpath, int attr);
int fs_fsnext(Machine *m);
void fs_now(uint16_t *tw, uint16_t *dw);
void fs_stat_times(const char *hostpath, uint16_t *tw, uint16_t *dw);

/* prg.c */
int prg_load(Machine *m, const char *hostpath, uint32_t tpa_start, uint32_t tpa_size,
             const char *cmdline, uint32_t envaddr, uint32_t *basepage_out);

/* os.c */
void os_install(Machine *m);
int32_t os_pexec(Machine *m, uint32_t nameptr, uint32_t cmdptr, uint32_t envptr);

/* helpers shared across the OS layer */
char *mem_cstr(Machine *m, uint32_t addr, char *buf, size_t bufsz);

#endif
