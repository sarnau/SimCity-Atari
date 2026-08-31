/*
 * problems.c - City evaluation problems + monthly advisory messages
 *              (Track B reconstruction, Phase 4)
 *
 * Hand-cleaned from the Ghidra decompile:
 *   detect_city_problems - Micropolis SendMessages: once per sim tick, post at most one
 *                    advisory ("More residential needed", "Traffic warning", ...).
 *   calc_2_score      - the yearly 0..1000 city assessment / mayor rating.
 *
 * Its companions eval_problems / vote_problems (score the seven "city problems", let
 * 100 simulated citizens vote, pick the four most-cited) were hand-written in 68000
 * assembly and live in asm/problems.s, not here.  Sozobon C: int = 16-bit.  The score
 * uses FFP floats in the original (shown here as native float, constants decoded).
 */
#include "../include/simcity.h"

/* Compute the 0..1000 city score (Micropolis CityEvaluation): start from the average
   city problem, apply multiplicative penalties for capped zones, poor road/police/fire
   service and severe unmet demand, weight by population growth, smooth against last
   year, and scale by the powered-zone fraction. */

/* SendMessages: one advisory per sim tick.  sim_clock&63 selects which check runs;
   the cases fall through in check order so a tick also covers everything "after" it,
   posting the first applicable message and returning.  Unhandled ticks fall back to
   the growth sweep (tick 1).  Each *_cap flag records whether a zone type is being
   held back for want of a special building. */

/* ---------------------------------------------------------------- problem evaluation */
/* These two open with movem (register-variable locals) rather than a LINK frame - Sozobon
   omits the frame for a void, no-parameter function.  They are C, not assembly. */

/* Score the seven city problems into g_table_problem (crime, pollution, land value, taxes,
   traffic, unemployment, fire), vote on them, and record the four worst in g_problem_order. */

/* Monte-Carlo vote over the problems: cycle round-robin and tally a vote whenever a random
   0..299 roll falls below that problem's severity, until 100 votes land or 600 rounds pass. */
