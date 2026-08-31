/*
 * edit_window.c - Editor (map) window loop  (Track B reconstruction, Phase 4)
 *
 * Hand-cleaned from the Ghidra decompile (all are C - they open with LINK).  The main
 * gameplay loop: the editor window's event handling (mouse tool use, the drag view box,
 * window scroll), its keyboard handler (tool shortcuts + arrow-key scrolling), and the
 * tool drag-interaction that actually places tiles.  AES via the GEMFAST wrappers.
 * Sozobon C: int = 16-bit.
 */
#include "../include/simcity.h"


/* Keyboard handling for the editor window: menu shortcuts, arrow-key scrolling, and the
   single-shot tool shortcuts (B/P/R/T over the map, Q to query the tile under the mouse). */

/* Apply the current tool at the mouse, with feedback and redraw; if the tool supports
   dragging (its descriptor's +2 byte), keep applying it along the mouse's path, with
   Shift constraining the drag to a straight horizontal/vertical line. */
