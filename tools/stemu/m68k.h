/* m68k.h - minimal user-mode Motorola 68000 interpreter.
 *
 * Scope: everything a Sozobon C / dLibs program emits.  Supervisor state,
 * exceptions, interrupts and the vector table are deliberately absent - the
 * Sozobon toolchain never leaves user mode (see docs/.../stemu-design.md).
 */
#ifndef M68K_H
#define M68K_H

#include <stdint.h>

typedef struct M68K M68K;

struct M68K {
    uint32_t d[8];
    uint32_t a[8];
    uint32_t pc;

    /* Condition codes, each stored as 0 or 1. */
    int fn, fz, fv, fc, fx;

    uint8_t *ram;
    uint32_t ramsize;

    int halted;

    /* TRAP #vec handler.  Called with pc already past the TRAP instruction. */
    void (*trap)(M68K *cpu, int vec);
    void *user;

    /* Set by the loader; used only for diagnostics. */
    uint32_t text_base, text_end;
};

void m68k_init(M68K *cpu, uint8_t *ram, uint32_t ramsize);
void m68k_run(M68K *cpu);   /* run until cpu->halted */

/* Memory access.  All accesses are bounds-checked; a violation is fatal. */
uint32_t m68k_rd8(M68K *cpu, uint32_t addr);
uint32_t m68k_rd16(M68K *cpu, uint32_t addr);
uint32_t m68k_rd32(M68K *cpu, uint32_t addr);
void m68k_wr8(M68K *cpu, uint32_t addr, uint32_t val);
void m68k_wr16(M68K *cpu, uint32_t addr, uint32_t val);
void m68k_wr32(M68K *cpu, uint32_t addr, uint32_t val);

/* Print CPU state and abort.  Used for unimplemented opcodes and bad accesses. */
void m68k_fatal(M68K *cpu, const char *fmt, ...);

#endif
