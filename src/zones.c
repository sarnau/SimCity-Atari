/*
 * zones.c - RCI zone handlers  (Track B reconstruction, Phase 4)
 *
 * Hand-cleaned residential / commercial / industrial zone tile processing plus the
 * per-tile population helpers.  Called from process_map_tile once per zone tile:
 * each adds the zone's population to the census, generates traffic toward its
 * demand type, and grows or shrinks the zone based on the R/C/I demand valve.
 *
 * Tile values use the TILE_TYPE enums.  Census counters use the (2026-07 corrected)
 * names res_pop/com_pop/ind_pop + res/com/ind_zone_count.  Sozobon C: int = 16-bit.
 *
 * The growth/shrink rolls use mix_rand_sim() - the simulation RNG's additive step over
 * g_sim_rng (byte-exact in src/asm/rng.s), matching the original DoResidential/DoCommercial/
 * DoIndustrial.  The +/-350 and +/-26380 constants are the Micropolis grow/shrink probability
 * thresholds (a demand score compared against a random value).
 */
#include "../include/simcity.h"

/* --------------------------------------------------- per-tile population helpers */




/* NB: res_zone_pop (count houses in the 3x3 around an empty zone) was hand-written
   in 68000 assembly and lives in asm/zones.s, not here. */

/* ----------------------------------------------------------------- zone handlers */

/* Residential zone (DoResidential; the misnamed road_tile_do - roads are handled by
   road_do in map_scan).  Adds population, sends residents commuting, grows/shrinks. */

/* Commercial zone (DoCommercial).  Adds population, generates shopper traffic,
   grows/shrinks on the commercial demand valve. */

/* Industrial zone (DoIndustrial).  Animates the smokestacks, adds population, generates
   freight traffic, grows/shrinks on the industrial demand valve. */

/* Count the developed residential house tiles in the 3x3 around the current zone centre
   (seeds an empty residential zone's starting population).  Frameless C - keeps its locals
   in registers, so it opens with movem rather than a LINK frame. */
