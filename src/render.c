/*
 * render.c - Rendering-pipeline C functions  (Track B reconstruction, Phase 4)
 *
 * Hand-cleaned from the Ghidra decompile (all are C - they open with LINK).  The parts
 * of the draw pipeline written in C: the GEM USERDEF image callback, Cohen-Sutherland
 * line clipping, the map view-box, the go-to blink, and the zone-fill stamper.
 *
 * The heavy raster primitives (blit_bitmap, blit_offscreen[_masked], draw_map_tile,
 * draw_line itself, the draw_minimap_* family, animate_tiles) are hand-written 68000
 * assembly and stay as such.  Sozobon C: int = 16-bit.
 */
#include "../include/simcity.h"

/* GEM USERDEF callback (USERBLK.ub_code): draw a custom image object - a 3D (or, when
   selected, flat-coloured) bevel drawn into the image, then the image blitted to screen
   clipped to g_screen_rect.  Registered on the map/graph content and title objects. */
short ud_draw_image(pb)
static PARMBLK *pb;
{
    IMAGE_DRAW_PARAM *img = pb->pb_parm;
    short r = pb->pb_rect.g_w - 1;                   /* image-local right / bottom edges */
    short b = pb->pb_rect.g_h - 1;
    GRECT clip, rect;

    set_blit_source(img->mfdb.fd_addr,
                    pb->pb_rect.g_w < 17 ? 3 : 4,
                    pb->pb_rect.g_w < 17 ? 8 : 16);  /* 8px vs 16px source cell */

    if ((pb->pb_currstate & 1) == 0) {               /* normal: 3D "raised" bevel, once */
        if (img->hasBorder != NO) {
            draw_line(0,     0, r,     0, COLOR_WHITE);
            draw_line(1,     1, r - 1, 1, COLOR_WHITE);
            draw_line(r,     1, r,     b, COLOR_BLACK);
            draw_line(r - 1, b, 1,     b, COLOR_BLACK);
            if (pb->pb_rect.g_w > 0x10) {            /* wide objects get a 2px bevel */
                draw_line(0,     1,     0,     b,     COLOR_WHITE);
                draw_line(1,     2,     1,     b - 1, COLOR_WHITE);
                draw_line(r - 1, 2,     r - 1, b - 1, COLOR_BLACK);
                draw_line(r - 2, b - 1, 2,     b - 1, COLOR_BLACK);
            }
            img->hasBorder = NO;
        }
    } else if (img->hasBorder == NO) {               /* selected: flat coloured frame */
        draw_line(0, 0, r, 0, img->color);
        draw_line(r, 0, r, b, img->color);
        draw_line(r, b, 0, b, img->color);
        draw_line(0, b, 0, 0, img->color);
        if (pb->pb_rect.g_w > 0x10) {
            draw_line(1,     1,     r - 1, 1,     img->color);
            draw_line(r - 1, 1,     r - 1, b - 1, img->color);
            draw_line(r - 1, b - 1, 1,     b - 1, img->color);
            draw_line(1,     b - 1, 1,     1,     img->color);
        }
        img->hasBorder = YES;
    }

    clip = pb->pb_clip;
    rect = pb->pb_rect;
    if (rc_intersect(&g_screen_rect, &clip) == NO || rc_intersect(&rect, &clip) == NO)
        return 0;                                    /* nothing visible */

    rect.g_x = clip.g_x - rect.g_x;                  /* source offset into the image */
    rect.g_y = clip.g_y - rect.g_y;
    rect.g_w = clip.g_w;
    rect.g_h = clip.g_h;
    blit_bitmap(&img->mfdb, &rect, (ushort *)&clip);
    return pb->pb_currstate & 8;                     /* report the selected bit */
}

/* Cohen-Sutherland outcode against the current clip rectangle. */
static int outcode(x, y)
short x;
short y;
{
    int c = 0;
    if (x < g_clip_xmin) c |= 1;
    if (y < g_clip_ymin) c |= 2;
    if (x > g_clip_xmax) c |= 4;
    if (y > g_clip_ymax) c |= 8;
    return c;
}

/* Aim the raster helpers (draw_line, draw_map_icon8, ...) at a destination bitmap: its base
   address, the row stride as a shift (log2 of the bytes-per-row, for y<<row_shift address
   math) and that same stride in bytes.  E.g. the 128px 4-plane graph bitmap = (buf, 6, 64). */
void set_blit_source(src, row_shift, row_bytes)
byte *src;
static short row_shift;
static long row_bytes;
{

    g_draw_dst_base  = src;
    g_draw_row_shift = row_shift;
    g_draw_row_bytes = row_bytes;
}

/* Wipe the 128x80 four-plane graph bitmap to its empty background.  Each 8-byte group is
   one 16-pixel span across the 4 interleaved planes (planes 0,1,3 = 0xffff, plane 2 = 0),
   i.e. a solid colour-11 fill; 640 groups cover all 5120 bytes. */
void clear_graph_bitmap()
{
    byte *p = g_graph_bitmap;
    short i;

    for (i = 0; i < 640; i++) {
        p[0] = p[1] = p[2] = p[3] = 0xff;   /* planes 0 and 1 */
        p[4] = p[5] = 0x00;                 /* plane 2         */
        p[6] = p[7] = 0xff;                 /* plane 3         */
        p += 8;
    }
}

/* Set the rectangle that clip_draw_line / outcode clip against.  The original stores each
   x/y pair with a single long move (g_clip_xmin+g_clip_ymin, then g_clip_xmax+g_clip_ymax);
   the four short writes below are equivalent. */
void set_graph_clip_rect(xmin, ymin, xmax, ymax)
static short xmin;
static short ymin;
static short xmax;
static short ymax;
{
    g_clip_xmin = xmin;
    g_clip_ymin = ymin;
    g_clip_xmax = xmax;
    g_clip_ymax = ymax;
}

/* Clip a line to the clip rectangle (Cohen-Sutherland), then draw it. */
void clip_draw_line(x1, y1, x2, y2, color)
short x1;
short y1;
short x2;
short y2;
COLOR color;
{
    int c1 = outcode(x1, y1);
    int c2 = outcode(x2, y2);

    while (c1 | c2) {
        if (c1 & c2)                                 /* both share an outside edge: reject */
            return;
        if (c1 == 0) {                               /* make (x1,y1) the outside endpoint */
            short tx = x1, ty = y1;                  /* K&R: declarations before statements */
            int tc = c1;
            x1 = x2; x2 = tx;
            y1 = y2; y2 = ty;
            c1 = c2; c2 = tc;
        }
        if (c1 & 1) {                                /* left */
            y1 += (short)((long)(y2 - y1) * (g_clip_xmin - x1) / (x2 - x1));
            x1 = g_clip_xmin;
        } else if (c1 & 2) {                         /* top */
            x1 += (short)((long)(x2 - x1) * (g_clip_ymin - y1) / (y2 - y1));
            y1 = g_clip_ymin;
        } else if (c1 & 4) {                         /* right */
            y1 += (short)((long)(y2 - y1) * (g_clip_xmax - x1) / (x2 - x1));
            x1 = g_clip_xmax;
        } else if (c1 & 8) {                         /* bottom */
            x1 += (short)((long)(x2 - x1) * (g_clip_ymax - y1) / (y2 - y1));
            y1 = g_clip_ymax;
        }
        c1 = outcode(x1, y1);
    }
    draw_line(x1, y1, x2, y2, color);
}

/* Move/redraw the dashed rubber-band box that shows the current tool footprint on the
   map, snapped to the 8px grid and clipped to the map view. */
void draw_map_view_box(rect)
GRECT *rect;
{
    static short unused_conn_flags_table[17] = {
    8, 8, 8, 8, 8, 8, 24, 24, 24, 24, 24, 32, 32, 32, 48, 32,
    8
};

    erase_map_view_box();
    g_view_box_rect.g_x = rect->g_x & 0xfff8;
    g_view_box_rect.g_y = rect->g_y & 0xfff8;
    g_view_box_rect.g_w = unused_conn_flags_table[g_current_tool];   /* tool footprint (px) */
    g_view_box_rect.g_h = g_view_box_rect.g_w;
    if (clip_rect_to_bounds(&g_view_box_rect.g_x, &g_win0_clip_rect.g_x) != NO) {
        draw_graph(g_window_table[0].handle, &g_view_box_rect.g_x, &g_win0_clip_rect);
        g_view_box_drawn = YES;
    } else {
        g_view_box_drawn = NO;
    }
}

/* Flash the map at the current notice location for ~250 ticks (the "go-to" attention
   blink), then restore the view. */
void blink_map_cursor()
{
    short saved = g_map_cursor;
    long  start = g_vbl_ticks;

    if (g_map_cursor == 0)                            /* keep room to decrement */
        g_map_cursor = 1;
    g_earthquake_shake = 0;

    while ((ulong)(g_vbl_ticks - start) < 0xfa) {
        play_sfx(SND_HONK);
        g_map_cursor--;
        draw_map_tile(&g_map_cursor, 0, 0);
        draw_all_sprites();
        draw_window_object(0, 0x13);
        task_yield(2);
        play_sfx(SND_HONK);
        g_map_cursor++;
        draw_map_tile(&g_map_cursor, 0, 0);
        draw_all_sprites();
        draw_window_object(0, 0x13);
        task_yield(2);
    }

    g_map_cursor = saved;
    draw_map_tile(&g_map_cursor, 0, 0);
    draw_all_sprites();
    draw_window_object(0, 0x13);
}

/* Stamp a service/special zone's building tiles into the size x size block around the
   zone centre, numbering them sequentially, over any empty tiles only. */
void draw_zone_area(base_tile, size)
TILE_TYPE base_tile;
int size;
{
    int tile = base_tile - (size + 1);
    int dx, dy;

    for (dy = 0; dy < size; dy++)
        for (dx = 0; dx < size; dx++, tile++) {
            TILE_TYPE *t = &map_col_ptrs[sim_x - 1 + dx][sim_y - 1 + dy];
            if ((*t & TILE_TYPEMASK) == 0)           /* only fill empty ground */
                *t = tile + (TILE_CONDUCT | TILE_BURNABLE);
        }
}

/* Stamp the 4x4 stadium tiles (switching between the empty and match-in-progress
   graphics) and mark the centre powered.  The per-tile word carries its animation/power
   flags; the -0x2000 adjustment folds them in (16-bit wrap). */
void draw_stadium_tiles(base_tile)
TILE_TYPE base_tile;
{
    int tile = base_tile - 5;
    int dx, dy;

    for (dx = 0; dx < 4; dx++)
        for (dy = 0; dy < 4; dy++, tile++)
            map_col_ptrs[sim_x - 1 + dx][sim_y - 1 + dy] = tile - 0x2000;

    map_col_ptrs[sim_x][sim_y] |= TILE_POWERED | TILE_ZONE;   /* centre stays a powered zone */
}

/* Update the four animated smoke/glow tiles around a power plant at (x,y). */
void draw_special_anim_tiles(x, y)
int x;
int y;
{
    static TILE_TYPE powerplant_anim_tile[4] = {
    COALSMOKE1, COALSMOKE2, COALSMOKE3, COALSMOKE4
};
    static short powerplant_anim_dx[4] = {
    1, 2, 1, 2
};
    static short powerplant_anim_dy[4] = {
    -1, -1, 0, 0
};

    int i;
    for (i = 0; i < 4; i++)
        map_col_ptrs[powerplant_anim_dx[i] + x][powerplant_anim_dy[i] + y] =
            powerplant_anim_tile[i] - 0x3800;            /* type + power/anim flags (16-bit wrap) */
}

/* Draw the minimap's editor-view box at the given point, and (when it fits) scroll the
   main map view to match - this is how clicking the minimap repositions the editor. */
void draw_editor_cursor_box(pt)
short *pt;
{
    erase_editor_cursor_box();
    g_cursor_box_rect.g_x = pt[0] + g_win1_clip_rect.g_x;
    g_cursor_box_rect.g_y = pt[1] + g_win1_clip_rect.g_y;
    g_cursor_box_rect.g_w = g_map_view_w;
    g_cursor_box_rect.g_h = g_map_view_h;
    if (clip_rect_to_bounds(&g_cursor_box_rect.g_x, &g_win1_clip_rect.g_x) != NO) {
        g_map_cursor = g_cursor_box_rect.g_x - g_win1_clip_rect.g_x;    /* sync main view origin */
        g_map_view_y = g_cursor_box_rect.g_y - g_win1_clip_rect.g_y;
        draw_graph(g_window_table[1].handle, &g_cursor_box_rect.g_x, &g_win1_clip_rect);
        g_cursor_box_drawn = YES;
    } else {
        g_cursor_box_drawn = NO;
    }
}

/* Erase the map-view outline in the editor window (XOR it away).  Frameless C - no LINK frame. */
void erase_map_view_box()
{
    if (g_view_box_drawn != NO) {
        draw_graph(g_window_table[0].handle, &g_view_box_rect.g_x, &g_win0_clip_rect);
        g_view_box_drawn = NO;
    }
}

/* Erase the cursor outline in the minimap window (XOR it away).  Frameless C. */
void erase_editor_cursor_box()
{
    if (g_cursor_box_drawn != NO) {
        draw_graph(g_window_table[1].handle, &g_cursor_box_rect.g_x, &g_win1_clip_rect);
        g_cursor_box_drawn = NO;
    }
}
