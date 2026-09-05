/*
 * viewbox.c - Minimap view box, editor cursor box, and the graph frame  (Phase 4)
 *
 * One original translation unit at 0x3e5e2..0x3e930, split out of render.c: the two
 * on-screen boxes that track what the editor and minimap are showing, the rectangle
 * clamp they share, and draw_graph, which outlines a window's content area.  All of
 * them work through GRECTs held in address registers.
 *
 * Sozobon C: int = 16-bit.
 */
#include "../include/simcity.h"


/* The commons this object owns, in the order the shipped binary allocates them.
   Sozobon LD gives a common its address where it is FIRST MENTIONED, and a module
   emits its own commons ahead of every symbol it references - so a definition here,
   in address order, is what puts this run where the original has it.  In data_bss.c
   (the last object) they would have been ordered by whoever referenced them first. */
BOOL g_box_drawn_cursor;
GRECT g_box_rect_cursor;

/* 0x5d0b2 / 0x5d0d2 / 0x5d0f2: the auto-connect tables.  Given the 4-bit mask of which
   neighbours a road, rail or power tile connects to, they give the tile id to draw -
   Micropolis calls them RoadTable, RailTable and WireTable, and rail and wire are the road
   table rebased to LHRAIL (226) and LHPOWER (210).  fix_single_tile in connect.s is the only
   reader and loads each base with movea.l #imm, which creates no reference Ghidra can see:
   that, not disuse, is why the export calls all three unused_*. */
short conn_road_tiles[16] = {
    66, 67, 66, 68, 67, 67, 69, 73, 66, 71, 66, 72, 70, 75, 74, 76
};

short conn_rail_tiles[16] = {
    226, 227, 226, 228, 227, 227, 229, 233, 226, 231, 226, 232, 230, 235, 234, 236
};

short conn_wire_tiles[16] = {
    210, 211, 210, 212, 211, 211, 213, 217, 210, 215, 210, 216, 214, 219, 218, 220
};

/* 0x5d112: the tool cursor's box size in PIXELS, indexed by g_tool.  box_map_view_draw uses
   it for both the width and the height, so the cursor is always square, and it too is reached
   only through an immediate.  Seventeen entries - one per tool INCLUDING TOOL_QUERY at 16. */
short tool_cursor_px[17] = {
    8, 8, 8, 8, 8, 8, 24, 24, 24, 24, 24, 32, 32, 32, 48, 32,
    8
};


/* Stamp a service/special zone's building tiles into the size x size block around the
   zone centre, numbering them sequentially, over any empty tiles only. */

/* Stamp the 4x4 stadium tiles (switching between the empty and match-in-progress
   graphics) and mark the centre powered.  The per-tile word carries its animation/power
   flags; the -0x2000 adjustment folds them in (16-bit wrap). */
void box_map_view_draw(rect)
register GRECT *rect;
{

    register GRECT *box = &g_vie2_rect;

    erase_map_view_box();
    box->g_x = rect->g_x & 0xfff8;
    box->g_y = rect->g_y & 0xfff8;
    box->g_h = tool_cursor_px[g_tool];                   /* square: w copied below */
    box->g_w = box->g_h;                                 /* height first, then copied */
    if (rect_to_bounds_clip(&box->g_x, &g_win0_clip_rect.g_x) != NO) {
        draw_graph(g_window_table[0].handle, &box->g_x, &g_win0_clip_rect);
        g_view_box_drawn = YES;
    } else {
        g_view_box_drawn = NO;
    }
}

/* Erase the map-view outline in the editor window (XOR it away).  Frameless C - no LINK frame. */
void erase_map_view_box()
{
    if (g_view_box_drawn != NO) {
        draw_graph(g_window_table[0].handle, &g_vie2_rect.g_x, &g_win0_clip_rect);
        g_view_box_drawn = NO;
    }
}

/* Draw the minimap's editor-view box at the given point, and (when it fits) scroll the
   main map view to match - this is how clicking the minimap repositions the editor. */
void draw_editor_cursor_box(pt)
GRECT *pt;                                           /* a GRECT, so the members are displacements */
{
    register GRECT *box;                             /* a3 */
    register GRECT *clip;                            /* a4 */
    register GRECT *view;                            /* a5 */

    box = &g_box_rect_cursor;
    clip = &g_win1_clip_rect;
    view = &g_mvrect;
    erase_editor_cursor_box();
    box->g_x = clip->g_x + pt->g_x;
    box->g_y = clip->g_y + pt->g_y;
    *(long *)&box->g_w = *(long *)&view->g_w;        /* w and h copied as one long */
    if (rect_to_bounds_clip(&box->g_x, &clip->g_x) != NO) {
        view->g_x = box->g_x - clip->g_x;            /* sync main view origin */
        view->g_y = box->g_y - clip->g_y;
        draw_graph(g_window_table[1].handle, &box->g_x, clip);
        g_box_drawn_cursor = YES;
    } else {
        g_box_drawn_cursor = NO;
    }
}

/* Erase the cursor outline in the minimap window (XOR it away).  Frameless C. */
void erase_editor_cursor_box()
{
    if (g_box_drawn_cursor != NO) {
        draw_graph(g_window_table[1].handle, &g_box_rect_cursor.g_x, &g_win1_clip_rect);
        g_box_drawn_cursor = NO;
    }
}

BOOL rect_to_bounds_clip(rect, bounds)
register short *rect;                                /* a3 */
short *bounds;                                       /* read off the frame, not a register */
{
    GRECT clipped;
    register GRECT *c = &clipped;                    /* a4 - the local is reached through it */

    clipped = *(GRECT *)rect;

    if (rc_intersect((GRECT *)bounds, c) != NO) {
        if (rect_equal((GRECT *)rect, c) == NO) {     /* partly outside: slide it inside */
            rect[0] -= rect[2] - c->g_w;
            rect[1] -= rect[3] - c->g_h;
        }
        return YES;
    }
    return NO;
}


void draw_graph(graph_win, data, clip_rect)
register short *data;
register GRECT *clip_rect;
short graph_win;
{
    GRECT r;
    short pts[20];                                    /* two 5-point polylines, back to back */
    register GRECT *rp = &r;

    hide_mouse();
    /* No x/y/w/h locals: the outer outline reads data[] directly, and the inner
       one is written as offsets from the outer, which is why the original's
       frame is exactly pts + r. */
    pts[0]  = data[0];
    pts[1]  = data[1];
    pts[2]  = data[0] + data[2] - 1;
    pts[3]  = data[1];
    pts[4]  = pts[2];
    pts[5]  = data[1] + data[3] - 1;
    pts[6]  = data[0];
    pts[7]  = pts[5];
    pts[8]  = data[0];
    pts[9]  = data[1] + 1;
    pts[10] = pts[0] + 1;                             /* inner outline, inset 1px */
    pts[11] = pts[1] + 1;
    pts[12] = pts[2] - 1;
    pts[13] = pts[3] + 1;
    pts[14] = pts[4] - 1;
    pts[15] = pts[5] - 1;
    pts[16] = pts[6] + 1;
    pts[17] = pts[7] - 1;
    pts[18] = pts[8] + 1;
    pts[19] = pts[9] + 1;

    wind_get(graph_win, WF_FIRSTXYWH, &r.g_x, &r.g_y, &r.g_w, &r.g_h);
    while (rp->g_w != 0 && rp->g_h != 0) {
        if (rc_intersect(&g_desk_area, rp) != NO && rc_intersect(clip_rect, rp) != NO) {
            set_clip(1, rp);
            v_pline(gl_vdi_handle, 5, pts);
            v_pline(gl_vdi_handle, 5, &pts[10]);
        }
        wind_get(graph_win, WF_NEXTXYWH, &r.g_x, &r.g_y, &r.g_w, &r.g_h);
    }
    set_clip(0, rp);
    show_mouse();
}
