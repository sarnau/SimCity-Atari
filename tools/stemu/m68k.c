/* m68k.c - minimal user-mode Motorola 68000 interpreter. */

#include "m68k.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

/* ------------------------------------------------------------------ */
/* diagnostics                                                         */
/* ------------------------------------------------------------------ */

void m68k_fatal(M68K *cpu, const char *fmt, ...)
{
    va_list ap;
    int i;

    fflush(stdout);
    fputs("\nstemu: fatal: ", stderr);
    va_start(ap, fmt);
    vfprintf(stderr, fmt, ap);
    va_end(ap);
    fputc('\n', stderr);

    fprintf(stderr, "  pc=%06x  (text %06x..%06x)\n",
            cpu->pc, cpu->text_base, cpu->text_end);
    for (i = 0; i < 8; i++)
        fprintf(stderr, "  d%d=%08x  a%d=%08x\n", i, cpu->d[i], i, cpu->a[i]);
    fprintf(stderr, "  flags x=%d n=%d z=%d v=%d c=%d\n",
            cpu->fx, cpu->fn, cpu->fz, cpu->fv, cpu->fc);
    exit(70);
}

/* ------------------------------------------------------------------ */
/* memory                                                              */
/* ------------------------------------------------------------------ */

#define CHK(a, n)                                                             \
    do {                                                                      \
        if ((a) + (n) > cpu->ramsize)                                         \
            m68k_fatal(cpu, "memory access out of range: %06x+%d", (a), (n)); \
    } while (0)

uint32_t m68k_rd8(M68K *cpu, uint32_t addr)
{
    addr &= 0xFFFFFF;
    CHK(addr, 1);
    return cpu->ram[addr];
}

uint32_t m68k_rd16(M68K *cpu, uint32_t addr)
{
    addr &= 0xFFFFFF;
    CHK(addr, 2);
    return ((uint32_t)cpu->ram[addr] << 8) | cpu->ram[addr + 1];
}

uint32_t m68k_rd32(M68K *cpu, uint32_t addr)
{
    addr &= 0xFFFFFF;
    CHK(addr, 4);
    return ((uint32_t)cpu->ram[addr] << 24) | ((uint32_t)cpu->ram[addr + 1] << 16) |
           ((uint32_t)cpu->ram[addr + 2] << 8) | cpu->ram[addr + 3];
}

void m68k_wr8(M68K *cpu, uint32_t addr, uint32_t val)
{
    addr &= 0xFFFFFF;
    CHK(addr, 1);
    cpu->ram[addr] = (uint8_t)val;
}

void m68k_wr16(M68K *cpu, uint32_t addr, uint32_t val)
{
    addr &= 0xFFFFFF;
    CHK(addr, 2);
    cpu->ram[addr] = (uint8_t)(val >> 8);
    cpu->ram[addr + 1] = (uint8_t)val;
}

void m68k_wr32(M68K *cpu, uint32_t addr, uint32_t val)
{
    addr &= 0xFFFFFF;
    CHK(addr, 4);
    cpu->ram[addr] = (uint8_t)(val >> 24);
    cpu->ram[addr + 1] = (uint8_t)(val >> 16);
    cpu->ram[addr + 2] = (uint8_t)(val >> 8);
    cpu->ram[addr + 3] = (uint8_t)val;
}

static uint32_t rdsz(M68K *cpu, uint32_t a, int sz)
{
    return sz == 1 ? m68k_rd8(cpu, a) : sz == 2 ? m68k_rd16(cpu, a) : m68k_rd32(cpu, a);
}

static void wrsz(M68K *cpu, uint32_t a, int sz, uint32_t v)
{
    if (sz == 1)
        m68k_wr8(cpu, a, v);
    else if (sz == 2)
        m68k_wr16(cpu, a, v);
    else
        m68k_wr32(cpu, a, v);
}

static uint32_t fetch16(M68K *cpu)
{
    uint32_t v = m68k_rd16(cpu, cpu->pc);
    cpu->pc += 2;
    return v;
}

static uint32_t fetch32(M68K *cpu)
{
    uint32_t v = m68k_rd32(cpu, cpu->pc);
    cpu->pc += 4;
    return v;
}

/* ------------------------------------------------------------------ */
/* flags                                                               */
/* ------------------------------------------------------------------ */

#define MASKS(sz) ((sz) == 1 ? 0xFFu : (sz) == 2 ? 0xFFFFu : 0xFFFFFFFFu)
#define MSBS(sz) ((sz) == 1 ? 0x80u : (sz) == 2 ? 0x8000u : 0x80000000u)

static void setnz(M68K *cpu, uint32_t v, int sz)
{
    cpu->fn = (v & MSBS(sz)) ? 1 : 0;
    cpu->fz = (v & MASKS(sz)) ? 0 : 1;
}

static void setlogic(M68K *cpu, uint32_t v, int sz)
{
    setnz(cpu, v, sz);
    cpu->fv = 0;
    cpu->fc = 0;
}

static uint32_t do_add(M68K *cpu, uint32_t dst, uint32_t src, int sz, int withx)
{
    uint32_t m = MASKS(sz), msb = MSBS(sz);
    uint32_t x = withx ? (uint32_t)cpu->fx : 0;
    uint64_t wide = (uint64_t)(dst & m) + (uint64_t)(src & m) + x;
    uint32_t res = (uint32_t)wide & m;

    cpu->fc = cpu->fx = (wide > m) ? 1 : 0;
    cpu->fv = (((src ^ res) & (dst ^ res)) & msb) ? 1 : 0;
    cpu->fn = (res & msb) ? 1 : 0;
    if (withx) {
        if (res & m)
            cpu->fz = 0; /* ADDX only ever clears Z */
    } else {
        cpu->fz = (res & m) ? 0 : 1;
    }
    return res;
}

static uint32_t do_sub(M68K *cpu, uint32_t dst, uint32_t src, int sz, int withx)
{
    uint32_t m = MASKS(sz), msb = MSBS(sz);
    uint32_t x = withx ? (uint32_t)cpu->fx : 0;
    uint64_t wide = (uint64_t)(dst & m) - (uint64_t)(src & m) - x;
    uint32_t res = (uint32_t)wide & m;

    cpu->fc = cpu->fx = ((wide >> 32) & 1) ? 1 : 0;
    cpu->fv = (((src ^ dst) & (dst ^ res)) & msb) ? 1 : 0;
    cpu->fn = (res & msb) ? 1 : 0;
    if (withx) {
        if (res & m)
            cpu->fz = 0;
    } else {
        cpu->fz = (res & m) ? 0 : 1;
    }
    return res;
}

/* CMP: like SUB but leaves X alone and discards the result. */
static void do_cmp(M68K *cpu, uint32_t dst, uint32_t src, int sz)
{
    int savex = cpu->fx;
    do_sub(cpu, dst, src, sz, 0);
    cpu->fx = savex;
}

static uint16_t get_ccr(M68K *cpu)
{
    return (uint16_t)((cpu->fx << 4) | (cpu->fn << 3) | (cpu->fz << 2) |
                      (cpu->fv << 1) | cpu->fc);
}

static void set_ccr(M68K *cpu, uint16_t v)
{
    cpu->fx = (v >> 4) & 1;
    cpu->fn = (v >> 3) & 1;
    cpu->fz = (v >> 2) & 1;
    cpu->fv = (v >> 1) & 1;
    cpu->fc = v & 1;
}

static int cond(M68K *cpu, int cc)
{
    switch (cc) {
    case 0:  return 1;                                  /* T  */
    case 1:  return 0;                                  /* F  */
    case 2:  return !cpu->fc && !cpu->fz;               /* HI */
    case 3:  return cpu->fc || cpu->fz;                 /* LS */
    case 4:  return !cpu->fc;                           /* CC */
    case 5:  return cpu->fc;                            /* CS */
    case 6:  return !cpu->fz;                           /* NE */
    case 7:  return cpu->fz;                            /* EQ */
    case 8:  return !cpu->fv;                           /* VC */
    case 9:  return cpu->fv;                            /* VS */
    case 10: return !cpu->fn;                           /* PL */
    case 11: return cpu->fn;                            /* MI */
    case 12: return cpu->fn == cpu->fv;                 /* GE */
    case 13: return cpu->fn != cpu->fv;                 /* LT */
    case 14: return !cpu->fz && (cpu->fn == cpu->fv);   /* GT */
    default: return cpu->fz || (cpu->fn != cpu->fv);    /* LE */
    }
}

/* ------------------------------------------------------------------ */
/* effective addresses                                                 */
/* ------------------------------------------------------------------ */

enum { EA_DREG, EA_AREG, EA_MEM, EA_IMM };

typedef struct {
    int kind;
    int reg;
    uint32_t addr; /* EA_MEM */
    uint32_t imm;  /* EA_IMM */
} EA;

/* Brief extension word: (d8,An,Xn) / (d8,PC,Xn). */
static uint32_t idxaddr(M68K *cpu, uint32_t base)
{
    uint16_t ext = (uint16_t)fetch16(cpu);
    int ri = (ext >> 12) & 15;
    uint32_t r = (ri & 8) ? cpu->a[ri & 7] : cpu->d[ri & 7];

    if (!(ext & 0x0800))
        r = (uint32_t)(int32_t)(int16_t)r; /* word index, sign-extended */
    return base + r + (uint32_t)(int32_t)(int8_t)(ext & 0xFF);
}

static void ea_calc(M68K *cpu, EA *e, int mode, int reg, int sz)
{
    e->reg = reg;
    switch (mode) {
    case 0:
        e->kind = EA_DREG;
        return;
    case 1:
        e->kind = EA_AREG;
        return;
    case 2:
        e->kind = EA_MEM;
        e->addr = cpu->a[reg];
        return;
    case 3: /* (An)+ */
        e->kind = EA_MEM;
        e->addr = cpu->a[reg];
        cpu->a[reg] += (sz == 1 && reg == 7) ? 2 : (uint32_t)sz;
        return;
    case 4: /* -(An) */
        e->kind = EA_MEM;
        cpu->a[reg] -= (sz == 1 && reg == 7) ? 2 : (uint32_t)sz;
        e->addr = cpu->a[reg];
        return;
    case 5: /* (d16,An) */
        e->kind = EA_MEM;
        e->addr = cpu->a[reg] + (uint32_t)(int32_t)(int16_t)fetch16(cpu);
        return;
    case 6: /* (d8,An,Xn) */
        e->kind = EA_MEM;
        e->addr = idxaddr(cpu, cpu->a[reg]);
        return;
    case 7:
        switch (reg) {
        case 0: /* (xxx).W */
            e->kind = EA_MEM;
            e->addr = (uint32_t)(int32_t)(int16_t)fetch16(cpu);
            return;
        case 1: /* (xxx).L */
            e->kind = EA_MEM;
            e->addr = fetch32(cpu);
            return;
        case 2: { /* (d16,PC) */
            uint32_t base = cpu->pc;
            e->kind = EA_MEM;
            e->addr = base + (uint32_t)(int32_t)(int16_t)fetch16(cpu);
            return;
        }
        case 3: { /* (d8,PC,Xn) */
            uint32_t base = cpu->pc;
            e->kind = EA_MEM;
            e->addr = idxaddr(cpu, base);
            return;
        }
        case 4: /* #imm */
            e->kind = EA_IMM;
            if (sz == 1)
                e->imm = fetch16(cpu) & 0xFF;
            else if (sz == 2)
                e->imm = fetch16(cpu);
            else
                e->imm = fetch32(cpu);
            return;
        }
        break;
    }
    m68k_fatal(cpu, "bad effective address mode %d reg %d", mode, reg);
}

static uint32_t ea_load(M68K *cpu, EA *e, int sz)
{
    switch (e->kind) {
    case EA_DREG: return cpu->d[e->reg] & MASKS(sz);
    case EA_AREG: return cpu->a[e->reg] & MASKS(sz);
    case EA_IMM:  return e->imm & MASKS(sz);
    default:      return rdsz(cpu, e->addr, sz);
    }
}

static void ea_store(M68K *cpu, EA *e, int sz, uint32_t val)
{
    uint32_t m = MASKS(sz);

    switch (e->kind) {
    case EA_DREG:
        cpu->d[e->reg] = (cpu->d[e->reg] & ~m) | (val & m);
        return;
    case EA_AREG: /* only reached via MOVEA-style paths; always full width */
        cpu->a[e->reg] = val;
        return;
    case EA_MEM:
        wrsz(cpu, e->addr, sz, val);
        return;
    default:
        m68k_fatal(cpu, "write to immediate operand");
    }
}

/* ------------------------------------------------------------------ */
/* shifts and rotates                                                  */
/* ------------------------------------------------------------------ */

static uint32_t do_shift(M68K *cpu, uint32_t val, int cnt, int sz, int type, int left)
{
    uint32_t m = MASKS(sz), msb = MSBS(sz);
    int i;

    val &= m;
    cpu->fv = 0;

    switch (type) {
    case 0: /* arithmetic */
        if (cnt == 0) {
            cpu->fc = 0;
        } else if (left) {
            for (i = 0; i < cnt; i++) {
                uint32_t nv;
                cpu->fc = cpu->fx = (val & msb) ? 1 : 0;
                nv = (val << 1) & m;
                if ((nv ^ val) & msb)
                    cpu->fv = 1;
                val = nv;
            }
        } else {
            for (i = 0; i < cnt; i++) {
                cpu->fc = cpu->fx = val & 1;
                val = ((val >> 1) | (val & msb)) & m;
            }
        }
        break;

    case 1: /* logical */
        if (cnt == 0) {
            cpu->fc = 0;
        } else if (left) {
            for (i = 0; i < cnt; i++) {
                cpu->fc = cpu->fx = (val & msb) ? 1 : 0;
                val = (val << 1) & m;
            }
        } else {
            for (i = 0; i < cnt; i++) {
                cpu->fc = cpu->fx = val & 1;
                val = (val >> 1) & m;
            }
        }
        break;

    case 2: /* rotate through X */
        if (cnt == 0) {
            cpu->fc = cpu->fx;
        } else if (left) {
            for (i = 0; i < cnt; i++) {
                int b = (val & msb) ? 1 : 0;
                val = ((val << 1) | (uint32_t)cpu->fx) & m;
                cpu->fx = cpu->fc = b;
            }
        } else {
            for (i = 0; i < cnt; i++) {
                int b = val & 1;
                val = ((val >> 1) | (cpu->fx ? msb : 0)) & m;
                cpu->fx = cpu->fc = b;
            }
        }
        break;

    default: /* plain rotate; X unaffected */
        if (cnt == 0) {
            cpu->fc = 0;
        } else if (left) {
            for (i = 0; i < cnt; i++) {
                int b = (val & msb) ? 1 : 0;
                val = ((val << 1) | (uint32_t)b) & m;
                cpu->fc = b;
            }
        } else {
            for (i = 0; i < cnt; i++) {
                int b = val & 1;
                val = ((val >> 1) | (b ? msb : 0)) & m;
                cpu->fc = b;
            }
        }
        break;
    }

    setnz(cpu, val, sz);
    return val;
}

/* ------------------------------------------------------------------ */
/* BCD (present for completeness; the Sozobon tools never use it)      */
/* ------------------------------------------------------------------ */

static uint32_t do_abcd(M68K *cpu, uint32_t dst, uint32_t src)
{
    unsigned lo = (dst & 0x0F) + (src & 0x0F) + (unsigned)cpu->fx;
    unsigned hi = ((dst >> 4) & 0x0F) + ((src >> 4) & 0x0F);
    unsigned res;

    if (lo > 9) {
        lo -= 10;
        hi++;
    }
    if (hi > 9) {
        hi -= 10;
        cpu->fc = cpu->fx = 1;
    } else {
        cpu->fc = cpu->fx = 0;
    }
    res = ((hi & 0x0F) << 4) | (lo & 0x0F);
    if (res)
        cpu->fz = 0;
    return res;
}

static uint32_t do_sbcd(M68K *cpu, uint32_t dst, uint32_t src)
{
    int lo = (int)(dst & 0x0F) - (int)(src & 0x0F) - cpu->fx;
    int hi = (int)((dst >> 4) & 0x0F) - (int)((src >> 4) & 0x0F);
    unsigned res;

    if (lo < 0) {
        lo += 10;
        hi--;
    }
    if (hi < 0) {
        hi += 10;
        cpu->fc = cpu->fx = 1;
    } else {
        cpu->fc = cpu->fx = 0;
    }
    res = (((unsigned)hi & 0x0F) << 4) | ((unsigned)lo & 0x0F);
    if (res)
        cpu->fz = 0;
    return res;
}

/* ------------------------------------------------------------------ */
/* MOVEM                                                               */
/* ------------------------------------------------------------------ */

static void do_movem(M68K *cpu, uint16_t op)
{
    uint16_t mask = (uint16_t)fetch16(cpu);
    int sz = (op & 0x40) ? 4 : 2;
    int dr = (op >> 10) & 1; /* 0 = reg->mem, 1 = mem->reg */
    int mode = (op >> 3) & 7;
    int reg = op & 7;
    int i;

    if (!dr && mode == 4) {
        /* -(An): registers stored in reverse order, A7 first. */
        uint32_t addr = cpu->a[reg];
        for (i = 0; i < 16; i++) {
            if (mask & (1u << i)) {
                uint32_t v = (i < 8) ? cpu->a[7 - i] : cpu->d[15 - i];
                addr -= (uint32_t)sz;
                wrsz(cpu, addr, sz, v);
            }
        }
        cpu->a[reg] = addr;
        return;
    }

    {
        uint32_t addr;
        if (mode == 3) {
            addr = cpu->a[reg];
        } else {
            EA e;
            ea_calc(cpu, &e, mode, reg, sz);
            if (e.kind != EA_MEM)
                m68k_fatal(cpu, "movem with register operand");
            addr = e.addr;
        }
        for (i = 0; i < 16; i++) {
            if (!(mask & (1u << i)))
                continue;
            if (dr) {
                uint32_t v = rdsz(cpu, addr, sz);
                if (sz == 2)
                    v = (uint32_t)(int32_t)(int16_t)v; /* word loads sign-extend */
                if (i < 8)
                    cpu->d[i] = v;
                else
                    cpu->a[i - 8] = v;
            } else {
                wrsz(cpu, addr, sz, (i < 8) ? cpu->d[i] : cpu->a[i - 8]);
            }
            addr += (uint32_t)sz;
        }
        if (mode == 3)
            cpu->a[reg] = addr;
    }
}

/* ------------------------------------------------------------------ */
/* instruction dispatch                                                */
/* ------------------------------------------------------------------ */

static const int SZTAB[4] = {1, 2, 4, 0}; /* opcode size field -> bytes */

static void step(M68K *cpu)
{
    uint32_t startpc = cpu->pc;
    uint16_t op = (uint16_t)fetch16(cpu);
    int mode = (op >> 3) & 7;
    int reg = op & 7;
    int rx = (op >> 9) & 7;
    EA e, d;

    switch (op >> 12) {

    /* -------------------------------------------------- 0: immediates */
    case 0x0:
        if ((op & 0xF038) == 0x0008) { /* MOVEP */
            int sz = (op & 0x40) ? 4 : 2;
            int dir = (op >> 7) & 1; /* 1 = reg -> mem */
            uint32_t addr = cpu->a[reg] + (uint32_t)(int32_t)(int16_t)fetch16(cpu);
            int i, n = sz;
            if (dir) {
                for (i = 0; i < n; i++)
                    m68k_wr8(cpu, addr + (uint32_t)(i * 2),
                             cpu->d[rx] >> ((n - 1 - i) * 8));
            } else {
                uint32_t v = 0;
                for (i = 0; i < n; i++)
                    v = (v << 8) | m68k_rd8(cpu, addr + (uint32_t)(i * 2));
                if (sz == 2)
                    cpu->d[rx] = (cpu->d[rx] & 0xFFFF0000u) | (v & 0xFFFF);
                else
                    cpu->d[rx] = v;
            }
            return;
        }
        if ((op & 0x0100) || (op & 0x0F00) == 0x0800) {
            /* bit operations */
            int bitnum;
            int sz;
            int kind;
            uint32_t val;
            if (op & 0x0100) {
                bitnum = (int)cpu->d[rx];
                kind = (op >> 6) & 3;
            } else {
                bitnum = (int)(fetch16(cpu) & 0xFF);
                kind = (op >> 6) & 3;
            }
            sz = (mode == 0) ? 4 : 1;
            bitnum &= (sz == 4) ? 31 : 7;
            ea_calc(cpu, &e, mode, reg, sz);
            val = ea_load(cpu, &e, sz);
            cpu->fz = (val & (1u << bitnum)) ? 0 : 1;
            switch (kind) {
            case 0: break;                                        /* BTST */
            case 1: ea_store(cpu, &e, sz, val ^ (1u << bitnum)); break;  /* BCHG */
            case 2: ea_store(cpu, &e, sz, val & ~(1u << bitnum)); break; /* BCLR */
            case 3: ea_store(cpu, &e, sz, val | (1u << bitnum)); break;  /* BSET */
            }
            return;
        }
        {
            int sz = SZTAB[(op >> 6) & 3];
            int kind = (op >> 9) & 7;
            uint32_t src, dst, res;

            if (sz == 0)
                m68k_fatal(cpu, "bad size in immediate op %04x at %06x", op, startpc);

            /* ORI/ANDI/EORI to CCR or SR */
            if (mode == 7 && reg == 4 && (kind == 0 || kind == 1 || kind == 5)) {
                uint32_t imm = (sz == 1) ? (fetch16(cpu) & 0xFF) : fetch16(cpu);
                uint16_t ccr = get_ccr(cpu);
                if (kind == 0)
                    ccr |= (uint16_t)imm;
                else if (kind == 1)
                    ccr &= (uint16_t)imm;
                else
                    ccr ^= (uint16_t)imm;
                set_ccr(cpu, ccr);
                return;
            }

            src = (sz == 1) ? (fetch16(cpu) & 0xFF) : (sz == 2) ? fetch16(cpu) : fetch32(cpu);
            ea_calc(cpu, &e, mode, reg, sz);
            dst = ea_load(cpu, &e, sz);

            switch (kind) {
            case 0: res = dst | src; setlogic(cpu, res, sz); ea_store(cpu, &e, sz, res); break;
            case 1: res = dst & src; setlogic(cpu, res, sz); ea_store(cpu, &e, sz, res); break;
            case 2: res = do_sub(cpu, dst, src, sz, 0); ea_store(cpu, &e, sz, res); break;
            case 3: res = do_add(cpu, dst, src, sz, 0); ea_store(cpu, &e, sz, res); break;
            case 5: res = dst ^ src; setlogic(cpu, res, sz); ea_store(cpu, &e, sz, res); break;
            case 6: do_cmp(cpu, dst, src, sz); break;
            default:
                m68k_fatal(cpu, "unimplemented immediate op %04x at %06x", op, startpc);
            }
            return;
        }

    /* -------------------------------------------------- 1,2,3: MOVE */
    case 0x1:
    case 0x2:
    case 0x3: {
        int sz = (op >> 12) == 1 ? 1 : (op >> 12) == 2 ? 4 : 2;
        int dmode = (op >> 6) & 7;
        uint32_t val;

        ea_calc(cpu, &e, mode, reg, sz);
        val = ea_load(cpu, &e, sz);

        if (dmode == 1) { /* MOVEA: sign-extend to 32 bits, no flags */
            if (sz == 1)
                m68k_fatal(cpu, "movea.b at %06x", startpc);
            cpu->a[rx] = (sz == 2) ? (uint32_t)(int32_t)(int16_t)val : val;
            return;
        }
        ea_calc(cpu, &d, dmode, rx, sz);
        setlogic(cpu, val, sz);
        ea_store(cpu, &d, sz, val);
        return;
    }

    /* -------------------------------------------------- 4: misc */
    case 0x4:
        if ((op & 0xF1C0) == 0x41C0) { /* LEA */
            ea_calc(cpu, &e, mode, reg, 4);
            if (e.kind != EA_MEM)
                m68k_fatal(cpu, "lea with non-memory operand at %06x", startpc);
            cpu->a[rx] = e.addr;
            return;
        }
        if ((op & 0xF1C0) == 0x4180) { /* CHK */
            int32_t bound, val;
            ea_calc(cpu, &e, mode, reg, 2);
            bound = (int32_t)(int16_t)ea_load(cpu, &e, 2);
            val = (int32_t)(int16_t)cpu->d[rx];
            if (val < 0 || val > bound)
                m68k_fatal(cpu, "CHK failed (%d vs %d) at %06x", val, bound, startpc);
            return;
        }
        if ((op & 0xFFC0) == 0x40C0) { /* MOVE SR,<ea> */
            ea_calc(cpu, &e, mode, reg, 2);
            ea_store(cpu, &e, 2, get_ccr(cpu));
            return;
        }
        if ((op & 0xFFC0) == 0x44C0) { /* MOVE <ea>,CCR */
            ea_calc(cpu, &e, mode, reg, 2);
            set_ccr(cpu, (uint16_t)(ea_load(cpu, &e, 2) & 0x1F));
            return;
        }
        if ((op & 0xFFC0) == 0x46C0) { /* MOVE <ea>,SR */
            ea_calc(cpu, &e, mode, reg, 2);
            set_ccr(cpu, (uint16_t)(ea_load(cpu, &e, 2) & 0x1F));
            return;
        }
        if ((op & 0xFF00) == 0x4000 || (op & 0xFF00) == 0x4400) { /* NEGX / NEG */
            int sz = SZTAB[(op >> 6) & 3];
            uint32_t val, res;
            if (sz == 0)
                m68k_fatal(cpu, "bad size %04x at %06x", op, startpc);
            ea_calc(cpu, &e, mode, reg, sz);
            val = ea_load(cpu, &e, sz);
            res = do_sub(cpu, 0, val, sz, (op & 0xFF00) == 0x4000);
            ea_store(cpu, &e, sz, res);
            return;
        }
        if ((op & 0xFF00) == 0x4200) { /* CLR */
            int sz = SZTAB[(op >> 6) & 3];
            if (sz == 0)
                m68k_fatal(cpu, "bad size %04x at %06x", op, startpc);
            ea_calc(cpu, &e, mode, reg, sz);
            /* The 68000 reads before writing, but the value is discarded. */
            ea_store(cpu, &e, sz, 0);
            cpu->fn = 0; cpu->fz = 1; cpu->fv = 0; cpu->fc = 0;
            return;
        }
        if ((op & 0xFF00) == 0x4600) { /* NOT */
            int sz = SZTAB[(op >> 6) & 3];
            uint32_t res;
            if (sz == 0)
                m68k_fatal(cpu, "bad size %04x at %06x", op, startpc);
            ea_calc(cpu, &e, mode, reg, sz);
            res = ~ea_load(cpu, &e, sz) & MASKS(sz);
            setlogic(cpu, res, sz);
            ea_store(cpu, &e, sz, res);
            return;
        }
        if ((op & 0xFFF8) == 0x4840) { /* SWAP */
            uint32_t v = cpu->d[reg];
            v = (v >> 16) | (v << 16);
            cpu->d[reg] = v;
            setlogic(cpu, v, 4);
            return;
        }
        if ((op & 0xFFC0) == 0x4800) { /* NBCD */
            ea_calc(cpu, &e, mode, reg, 1);
            ea_store(cpu, &e, 1, do_sbcd(cpu, 0, ea_load(cpu, &e, 1)));
            return;
        }
        if ((op & 0xFFC0) == 0x4840) { /* PEA */
            ea_calc(cpu, &e, mode, reg, 4);
            if (e.kind != EA_MEM)
                m68k_fatal(cpu, "pea with non-memory operand at %06x", startpc);
            cpu->a[7] -= 4;
            m68k_wr32(cpu, cpu->a[7], e.addr);
            return;
        }
        if ((op & 0xFFB8) == 0x4880) { /* EXT */
            if (op & 0x40)
                cpu->d[reg] = (uint32_t)(int32_t)(int16_t)cpu->d[reg];
            else
                cpu->d[reg] = (cpu->d[reg] & 0xFFFF0000u) |
                              ((uint32_t)(int32_t)(int8_t)cpu->d[reg] & 0xFFFF);
            setlogic(cpu, cpu->d[reg], (op & 0x40) ? 4 : 2);
            return;
        }
        if ((op & 0xFB80) == 0x4880) { /* MOVEM */
            do_movem(cpu, op);
            return;
        }
        if (op == 0x4AFC)
            m68k_fatal(cpu, "ILLEGAL instruction at %06x", startpc);
        if ((op & 0xFFC0) == 0x4AC0) { /* TAS */
            uint32_t v;
            ea_calc(cpu, &e, mode, reg, 1);
            v = ea_load(cpu, &e, 1);
            setlogic(cpu, v, 1);
            ea_store(cpu, &e, 1, v | 0x80);
            return;
        }
        if ((op & 0xFF00) == 0x4A00) { /* TST */
            int sz = SZTAB[(op >> 6) & 3];
            if (sz == 0)
                m68k_fatal(cpu, "bad size %04x at %06x", op, startpc);
            ea_calc(cpu, &e, mode, reg, sz);
            setlogic(cpu, ea_load(cpu, &e, sz), sz);
            return;
        }
        if ((op & 0xFFF0) == 0x4E40) { /* TRAP #n */
            if (!cpu->trap)
                m68k_fatal(cpu, "TRAP #%d with no handler at %06x", op & 15, startpc);
            cpu->trap(cpu, op & 15);
            return;
        }
        if ((op & 0xFFF8) == 0x4E50) { /* LINK */
            int32_t disp = (int32_t)(int16_t)fetch16(cpu);
            cpu->a[7] -= 4;
            m68k_wr32(cpu, cpu->a[7], cpu->a[reg]);
            cpu->a[reg] = cpu->a[7];
            cpu->a[7] += (uint32_t)disp;
            return;
        }
        if ((op & 0xFFF8) == 0x4E58) { /* UNLK */
            cpu->a[7] = cpu->a[reg];
            cpu->a[reg] = m68k_rd32(cpu, cpu->a[7]);
            cpu->a[7] += 4;
            return;
        }
        if (op == 0x4E71) /* NOP */
            return;
        if (op == 0x4E75) { /* RTS */
            cpu->pc = m68k_rd32(cpu, cpu->a[7]);
            cpu->a[7] += 4;
            return;
        }
        if (op == 0x4E77) { /* RTR */
            set_ccr(cpu, (uint16_t)(m68k_rd16(cpu, cpu->a[7]) & 0x1F));
            cpu->a[7] += 2;
            cpu->pc = m68k_rd32(cpu, cpu->a[7]);
            cpu->a[7] += 4;
            return;
        }
        if (op == 0x4E76) { /* TRAPV */
            if (cpu->fv)
                m68k_fatal(cpu, "TRAPV taken at %06x", startpc);
            return;
        }
        if ((op & 0xFFC0) == 0x4E80) { /* JSR */
            ea_calc(cpu, &e, mode, reg, 4);
            if (e.kind != EA_MEM)
                m68k_fatal(cpu, "jsr with non-memory operand at %06x", startpc);
            cpu->a[7] -= 4;
            m68k_wr32(cpu, cpu->a[7], cpu->pc);
            cpu->pc = e.addr;
            return;
        }
        if ((op & 0xFFC0) == 0x4EC0) { /* JMP */
            ea_calc(cpu, &e, mode, reg, 4);
            if (e.kind != EA_MEM)
                m68k_fatal(cpu, "jmp with non-memory operand at %06x", startpc);
            cpu->pc = e.addr;
            return;
        }
        m68k_fatal(cpu, "unimplemented opcode %04x at %06x", op, startpc);
        return;

    /* -------------------------------------------------- 5: ADDQ/SUBQ/Scc/DBcc */
    case 0x5: {
        int sz = SZTAB[(op >> 6) & 3];

        if (sz == 0) {
            int cc = (op >> 8) & 15;
            if (mode == 1) { /* DBcc */
                int32_t disp = (int32_t)(int16_t)fetch16(cpu);
                uint32_t base = cpu->pc - 2;
                if (!cond(cpu, cc)) {
                    uint16_t v = (uint16_t)(cpu->d[reg] & 0xFFFF);
                    v = (uint16_t)(v - 1);
                    cpu->d[reg] = (cpu->d[reg] & 0xFFFF0000u) | v;
                    if (v != 0xFFFF)
                        cpu->pc = base + (uint32_t)disp;
                }
                return;
            }
            /* Scc */
            ea_calc(cpu, &e, mode, reg, 1);
            ea_store(cpu, &e, 1, cond(cpu, cc) ? 0xFF : 0x00);
            return;
        }
        {
            uint32_t imm = rx ? (uint32_t)rx : 8u;
            uint32_t val, res;
            ea_calc(cpu, &e, mode, reg, sz);
            if (e.kind == EA_AREG) { /* full 32-bit, no flags */
                if (op & 0x0100)
                    cpu->a[reg] -= imm;
                else
                    cpu->a[reg] += imm;
                return;
            }
            val = ea_load(cpu, &e, sz);
            res = (op & 0x0100) ? do_sub(cpu, val, imm, sz, 0)
                                : do_add(cpu, val, imm, sz, 0);
            ea_store(cpu, &e, sz, res);
            return;
        }
    }

    /* -------------------------------------------------- 6: Bcc/BSR/BRA */
    case 0x6: {
        int cc = (op >> 8) & 15;
        int32_t disp = (int32_t)(int8_t)(op & 0xFF);
        uint32_t base = cpu->pc;

        if ((op & 0xFF) == 0x00) {
            disp = (int32_t)(int16_t)fetch16(cpu);
        } else if ((op & 0xFF) == 0xFF) {
            m68k_fatal(cpu, "32-bit branch displacement (68020+) at %06x", startpc);
        }

        if (cc == 1) { /* BSR */
            cpu->a[7] -= 4;
            m68k_wr32(cpu, cpu->a[7], cpu->pc);
            cpu->pc = base + (uint32_t)disp;
            return;
        }
        if (cond(cpu, cc))
            cpu->pc = base + (uint32_t)disp;
        return;
    }

    /* -------------------------------------------------- 7: MOVEQ */
    case 0x7:
        if (op & 0x0100)
            m68k_fatal(cpu, "unimplemented opcode %04x at %06x", op, startpc);
        cpu->d[rx] = (uint32_t)(int32_t)(int8_t)(op & 0xFF);
        setlogic(cpu, cpu->d[rx], 4);
        return;

    /* -------------------------------------------------- 8: OR/DIV/SBCD */
    case 0x8: {
        int opmode = (op >> 6) & 7;

        if ((op & 0xF1F0) == 0x8100) { /* SBCD */
            if (op & 8) {
                uint32_t sa, da;
                cpu->a[reg] -= (reg == 7) ? 2 : 1;
                sa = cpu->a[reg];
                cpu->a[rx] -= (rx == 7) ? 2 : 1;
                da = cpu->a[rx];
                m68k_wr8(cpu, da, do_sbcd(cpu, m68k_rd8(cpu, da), m68k_rd8(cpu, sa)));
            } else {
                cpu->d[rx] = (cpu->d[rx] & 0xFFFFFF00u) |
                             do_sbcd(cpu, cpu->d[rx] & 0xFF, cpu->d[reg] & 0xFF);
            }
            return;
        }
        if (opmode == 3 || opmode == 7) { /* DIVU / DIVS */
            uint32_t src;
            ea_calc(cpu, &e, mode, reg, 2);
            src = ea_load(cpu, &e, 2);
            if (src == 0)
                m68k_fatal(cpu, "division by zero at %06x", startpc);
            cpu->fc = 0;
            if (opmode == 3) {
                uint32_t dst = cpu->d[rx];
                uint32_t q = dst / src, r = dst % src;
                if (q > 0xFFFF) {
                    cpu->fv = 1;
                } else {
                    cpu->fv = 0;
                    setnz(cpu, q, 2);
                    cpu->d[rx] = ((r & 0xFFFF) << 16) | (q & 0xFFFF);
                }
            } else {
                int32_t dst = (int32_t)cpu->d[rx];
                int32_t s = (int32_t)(int16_t)src;
                int32_t q = dst / s, r = dst % s;
                if (q < -32768 || q > 32767) {
                    cpu->fv = 1;
                } else {
                    cpu->fv = 0;
                    setnz(cpu, (uint32_t)q, 2);
                    cpu->d[rx] = (((uint32_t)r & 0xFFFF) << 16) | ((uint32_t)q & 0xFFFF);
                }
            }
            return;
        }
        {
            int sz = SZTAB[opmode & 3];
            uint32_t res;
            ea_calc(cpu, &e, mode, reg, sz);
            if (opmode < 3) {
                res = (cpu->d[rx] | ea_load(cpu, &e, sz)) & MASKS(sz);
                setlogic(cpu, res, sz);
                cpu->d[rx] = (cpu->d[rx] & ~MASKS(sz)) | res;
            } else {
                res = (ea_load(cpu, &e, sz) | cpu->d[rx]) & MASKS(sz);
                setlogic(cpu, res, sz);
                ea_store(cpu, &e, sz, res);
            }
            return;
        }
    }

    /* -------------------------------------------------- 9,D: SUB/ADD */
    case 0x9:
    case 0xD: {
        int isadd = (op >> 12) == 0xD;
        int opmode = (op >> 6) & 7;

        if ((op & 0xF130) == (isadd ? 0xD100 : 0x9100) && opmode != 3 && opmode != 7) {
            /* ADDX / SUBX */
            int sz = SZTAB[opmode & 3];
            if (op & 8) {
                uint32_t sa, da, s, dv;
                cpu->a[reg] -= (sz == 1 && reg == 7) ? 2 : (uint32_t)sz;
                sa = cpu->a[reg];
                cpu->a[rx] -= (sz == 1 && rx == 7) ? 2 : (uint32_t)sz;
                da = cpu->a[rx];
                s = rdsz(cpu, sa, sz);
                dv = rdsz(cpu, da, sz);
                wrsz(cpu, da, sz,
                     isadd ? do_add(cpu, dv, s, sz, 1) : do_sub(cpu, dv, s, sz, 1));
            } else {
                uint32_t res = isadd
                    ? do_add(cpu, cpu->d[rx], cpu->d[reg], sz, 1)
                    : do_sub(cpu, cpu->d[rx], cpu->d[reg], sz, 1);
                cpu->d[rx] = (cpu->d[rx] & ~MASKS(sz)) | (res & MASKS(sz));
            }
            return;
        }
        if (opmode == 3 || opmode == 7) { /* ADDA / SUBA */
            int sz = (opmode == 3) ? 2 : 4;
            uint32_t src;
            ea_calc(cpu, &e, mode, reg, sz);
            src = ea_load(cpu, &e, sz);
            if (sz == 2)
                src = (uint32_t)(int32_t)(int16_t)src;
            cpu->a[rx] = isadd ? cpu->a[rx] + src : cpu->a[rx] - src;
            return;
        }
        {
            int sz = SZTAB[opmode & 3];
            uint32_t res;
            ea_calc(cpu, &e, mode, reg, sz);
            if (opmode < 3) {
                uint32_t src = ea_load(cpu, &e, sz);
                res = isadd ? do_add(cpu, cpu->d[rx], src, sz, 0)
                            : do_sub(cpu, cpu->d[rx], src, sz, 0);
                cpu->d[rx] = (cpu->d[rx] & ~MASKS(sz)) | (res & MASKS(sz));
            } else {
                uint32_t dst = ea_load(cpu, &e, sz);
                res = isadd ? do_add(cpu, dst, cpu->d[rx], sz, 0)
                            : do_sub(cpu, dst, cpu->d[rx], sz, 0);
                ea_store(cpu, &e, sz, res);
            }
            return;
        }
    }

    /* -------------------------------------------------- B: CMP/EOR/CMPM */
    case 0xB: {
        int opmode = (op >> 6) & 7;

        if (opmode == 3 || opmode == 7) { /* CMPA */
            int sz = (opmode == 3) ? 2 : 4;
            uint32_t src;
            ea_calc(cpu, &e, mode, reg, sz);
            src = ea_load(cpu, &e, sz);
            if (sz == 2)
                src = (uint32_t)(int32_t)(int16_t)src;
            do_cmp(cpu, cpu->a[rx], src, 4);
            return;
        }
        if (opmode < 3) { /* CMP */
            int sz = SZTAB[opmode];
            ea_calc(cpu, &e, mode, reg, sz);
            do_cmp(cpu, cpu->d[rx], ea_load(cpu, &e, sz), sz);
            return;
        }
        {
            int sz = SZTAB[opmode & 3];
            if (mode == 1) { /* CMPM (Ay)+,(Ax)+ */
                uint32_t sa = cpu->a[reg], da;
                cpu->a[reg] += (sz == 1 && reg == 7) ? 2 : (uint32_t)sz;
                da = cpu->a[rx];
                cpu->a[rx] += (sz == 1 && rx == 7) ? 2 : (uint32_t)sz;
                do_cmp(cpu, rdsz(cpu, da, sz), rdsz(cpu, sa, sz), sz);
                return;
            }
            /* EOR Dn,<ea> */
            {
                uint32_t res;
                ea_calc(cpu, &e, mode, reg, sz);
                res = (ea_load(cpu, &e, sz) ^ cpu->d[rx]) & MASKS(sz);
                setlogic(cpu, res, sz);
                ea_store(cpu, &e, sz, res);
            }
            return;
        }
    }

    /* -------------------------------------------------- C: AND/MUL/ABCD/EXG */
    case 0xC: {
        int opmode = (op >> 6) & 7;

        if ((op & 0xF1F8) == 0xC140) { /* EXG Dx,Dy */
            uint32_t t = cpu->d[rx];
            cpu->d[rx] = cpu->d[reg];
            cpu->d[reg] = t;
            return;
        }
        if ((op & 0xF1F8) == 0xC148) { /* EXG Ax,Ay */
            uint32_t t = cpu->a[rx];
            cpu->a[rx] = cpu->a[reg];
            cpu->a[reg] = t;
            return;
        }
        if ((op & 0xF1F8) == 0xC188) { /* EXG Dx,Ay */
            uint32_t t = cpu->d[rx];
            cpu->d[rx] = cpu->a[reg];
            cpu->a[reg] = t;
            return;
        }
        if ((op & 0xF1F0) == 0xC100) { /* ABCD */
            if (op & 8) {
                uint32_t sa, da;
                cpu->a[reg] -= (reg == 7) ? 2 : 1;
                sa = cpu->a[reg];
                cpu->a[rx] -= (rx == 7) ? 2 : 1;
                da = cpu->a[rx];
                m68k_wr8(cpu, da, do_abcd(cpu, m68k_rd8(cpu, da), m68k_rd8(cpu, sa)));
            } else {
                cpu->d[rx] = (cpu->d[rx] & 0xFFFFFF00u) |
                             do_abcd(cpu, cpu->d[rx] & 0xFF, cpu->d[reg] & 0xFF);
            }
            return;
        }
        if (opmode == 3 || opmode == 7) { /* MULU / MULS */
            uint32_t src, res;
            ea_calc(cpu, &e, mode, reg, 2);
            src = ea_load(cpu, &e, 2);
            if (opmode == 3)
                res = (uint32_t)((src & 0xFFFF) * (cpu->d[rx] & 0xFFFF));
            else
                res = (uint32_t)((int32_t)(int16_t)src * (int32_t)(int16_t)cpu->d[rx]);
            cpu->d[rx] = res;
            setlogic(cpu, res, 4);
            return;
        }
        {
            int sz = SZTAB[opmode & 3];
            uint32_t res;
            ea_calc(cpu, &e, mode, reg, sz);
            if (opmode < 3) {
                res = (cpu->d[rx] & ea_load(cpu, &e, sz)) & MASKS(sz);
                setlogic(cpu, res, sz);
                cpu->d[rx] = (cpu->d[rx] & ~MASKS(sz)) | res;
            } else {
                res = (ea_load(cpu, &e, sz) & cpu->d[rx]) & MASKS(sz);
                setlogic(cpu, res, sz);
                ea_store(cpu, &e, sz, res);
            }
            return;
        }
    }

    /* -------------------------------------------------- E: shifts */
    case 0xE: {
        if ((op & 0xF0C0) == 0xE0C0) { /* memory shift, always one bit, word */
            int type = (op >> 9) & 3;
            int left = (op >> 8) & 1;
            uint32_t v;
            ea_calc(cpu, &e, mode, reg, 2);
            v = ea_load(cpu, &e, 2);
            ea_store(cpu, &e, 2, do_shift(cpu, v, 1, 2, type, left));
            return;
        }
        {
            int sz = SZTAB[(op >> 6) & 3];
            int left = (op >> 8) & 1;
            int type = (op >> 3) & 3;
            int cnt;
            if (sz == 0)
                m68k_fatal(cpu, "bad shift size %04x at %06x", op, startpc);
            if (op & 0x20)
                cnt = (int)(cpu->d[rx] & 63);
            else
                cnt = rx ? rx : 8;
            cpu->d[reg] = (cpu->d[reg] & ~MASKS(sz)) |
                          (do_shift(cpu, cpu->d[reg], cnt, sz, type, left) & MASKS(sz));
            return;
        }
    }

    default:
        m68k_fatal(cpu, "unimplemented opcode %04x at %06x", op, startpc);
    }
}

/* ------------------------------------------------------------------ */
/* public entry points                                                 */
/* ------------------------------------------------------------------ */

void m68k_init(M68K *cpu, uint8_t *ram, uint32_t ramsize)
{
    int i;
    for (i = 0; i < 8; i++) {
        cpu->d[i] = 0;
        cpu->a[i] = 0;
    }
    cpu->pc = 0;
    cpu->fn = cpu->fz = cpu->fv = cpu->fc = cpu->fx = 0;
    cpu->ram = ram;
    cpu->ramsize = ramsize;
    cpu->halted = 0;
    cpu->trap = 0;
    cpu->user = 0;
    cpu->text_base = cpu->text_end = 0;
}

void m68k_run(M68K *cpu)
{
    while (!cpu->halted)
        step(cpu);
}
