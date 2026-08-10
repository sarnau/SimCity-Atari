/*
 * eval.c - Zone demand scoring  (Track B reconstruction, Phase 4)
 *
 * Hand-cleaned from the Ghidra decompile.  These score the "desirability" of the
 * current zone tile (sim_x, sim_y); do_residential/commercial/industrial in zones.c
 * add the matching demand valve and compare the total against the RNG to grow/shrink.
 * Pure integer math (no FFP floats).  Sozobon C: int = 16-bit.
 */
#include "../include/simcity.h"

/* Land-value / pollution overlays are the 60x50 half-resolution maps, sampled at
   (sim_x>>1, sim_y>>1). */
#define LAND(x, y)  land_value_ptrs[(x) >> 1][(y) >> 1]
#define POLL(x, y)  pollution_ptrs[(x) >> 1][(y) >> 1]

/* Land-value grade 0..3 for the current tile (Micropolis EvalLot classes), from
   (land_value - pollution).  Chooses which house/building tile a zone grows into. */
short eval_land_value(void)
{
    int v = LAND(sim_x, sim_y) - POLL(sim_x, sim_y);
    if (v < 0x1e) return 0;      /* < 30  */
    if (v < 0x50) return 1;      /* < 80  */
    if (v < 0x96) return 2;      /* < 150 */
    return 3;
}

/* Residential desirability, -3000..+3000 (EvalRes).  Unreachable (traffic<0)
   zones score the floor; otherwise (land_value - pollution)*32, capped, recentred. */
short eval_residential(short traffic)
{
    int v;
    if (traffic < 0) return -3000;              /* no road access */
    v = LAND(sim_x, sim_y) - POLL(sim_x, sim_y);
    if (v < 0) v = 0;
    else       v *= 0x20;
    if (v > 6000) v = 6000;
    return v - 3000;
}

/* Commercial desirability (EvalCom): the precomputed 15x13 commercial-rate map
   (g_com_rate_map, row stride 0x1a bytes) sampled per 8x8-tile block. */
short eval_commercial(int traffic)
{
    if (traffic < 0) return -3000;              /* no road access */
    return *(short *)((char *)g_com_rate_map + (sim_x >> 3) * 0x1a + (sim_y >> 3) * 2);
}

/* Industrial desirability (EvalInd): SimCity gives industry no positive pull -
   only a penalty for having no road access. */
short eval_industrial(int traffic)
{
    return (traffic < 0) ? -1000 : 0;
}
