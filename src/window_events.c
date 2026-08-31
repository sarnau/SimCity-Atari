/*
 * window_events.c - GEM window event handling  (Track B reconstruction, Phase 4)
 *
 * Hand-cleaned from the Ghidra decompile (all are C - they open with LINK).  Dispatch of
 * AES window messages, the map-window zoom toggle, the mouse-interaction refresh, and the
 * main-window title bar.  Drives the AES only through the GEMFAST wrappers.
 * Sozobon C: int = 16-bit.
 */
#include "../include/simcity.h"


/* Refresh after mouse interaction over the map.  A right-button drag (unless the tool is
   the bulldozer) drags the map-view box; otherwise it's a normal tool interaction. */


/* Rebuild the main window's title ("<city> <Month> <year>  $<funds>") when the month,
   year or treasury changes, then refresh tool affordability. */

/* The background window-refresh task: an endless throttle-driven loop that ticks the status
   ticker, animates + redraws the editor map, refreshes the minimap and graph windows when
   their census/overlays change, blinks the map/cursor boxes, and services pending budget.
   Update intervals run a touch faster on 60Hz NTSC than on 50Hz PAL. */
