/*
 * notice.c - Pending-notice handling  (Track B reconstruction, Phase 4)
 *
 * Hand-cleaned from the Ghidra decompile (bring_win_to_top is C - it opens with LINK).
 * When the simulation raises a notice (g_cur2_notice), this flashes/enables the
 * go-to-notice button, optionally auto-scrolls the map to the event, and loads the
 * scrolling ticker text.  AES via the GEMFAST wrappers.  Sozobon C: int = 16-bit.
 *
 * g_msg_table[] is MSG_INFO { short priority; char *text }.  Entry [0] doubles as the
 * ticker scroll state.  NB: the binary reads a notice's type from the *next* slot's
 * priority (g_msg_table[idx+1]) while taking its text from g_msg_table[idx] - a quirk of
 * the original's table indexing, preserved here.
 */
#include "../include/simcity.h"

