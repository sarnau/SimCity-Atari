/*
 * rci.c - RCI demand engine (sim_frame)  (Track B reconstruction, Phase 4)
 *
 * Hand-cleaned from the Ghidra decompile (sim_frame is C - it opens with LINK).  The
 * major per-tick pass (Micropolis SetValves): recompute the residential / commercial /
 * industrial demand valves from population and the recent history graphs.
 *
 * The original does this in the Motorola FFP float library (fp_itof/fp_add/fp_cmp/...);
 * shown here as native float arithmetic, with every FFP constant decoded to its real
 * value (Ghidra had rendered the FFP words as garbage IEEE floats).  The fp_cmp clamps
 * were recovered from the disassembly: the two idioms mean "x > k" and "x < k".
 * Sozobon C: int = 16-bit; the demand valves are short.
 */
#include "../include/simcity.h"

/* Nudge a demand valve by its (float) delta while it stays inside +/-limit, then hard-
   clamp it to that range. */
static void apply_valve(valve, delta, limit)
short *valve;
float delta;
int limit;
{
    if (delta > 0.0 && *valve < limit)   *valve += (int)delta;   /* rising demand   */
    if (delta < 0.0 && *valve > -limit)  *valve += (int)delta;   /* falling demand  */
    if (*valve >  limit) *valve = limit;
    if (*valve < -limit) *valve = -limit;
}

