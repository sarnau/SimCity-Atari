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
   clipped to g_rect_screen.  Registered on the map/graph content and title objects. */

/* Cohen-Sutherland outcode against the current clip rectangle. */
int outcode(x, y)
short x;
short y;
{
    int c = 0;
    if (x < g_xmin_clip) c |= 1;
    if (y < g_ymin_clip) c |= 2;
    if (x > g_clip_xmax) c |= 4;
    if (y > g_ymax_clip) c |= 8;
    return c;
}

/* Aim the raster helpers (draw_line, icon8_map_draw, ...) at a destination bitmap: its base
   address, the row stride as a shift (log2 of the bytes-per-row, for y<<row_shift address
   math) and that same stride in bytes.  E.g. the 128px 4-plane graph bitmap = (buf, 6, 64). */
void do_special_zone(powered)
int powered;    /* truthy power flag, not 0/1: test zero/non-zero only - see check_power() */
{
    static short meltdown_chance_by_level[3] = {
    30000, 15000, 9000
};

    short effect;

    switch (cur_tile) {

    case NUCLEAR:
        /* random meltdown chance scaled by difficulty */
        if (sim_rand(meltdown_chance_by_level[g_game_level]) == 0 && g_disabled_disasters == NO) {
            do_meltdown(sim_x, sim_y);
            break;
        }
        nuclear_plant_count++;
        if (!(sim_clock & 7)) draw_zone_area(NUCLEAR, 4);
        stack_push_power();                              /* seed the power flood */
        map_col_ptrs[sim_x][sim_y + 1] = NUKE_ANIM;      /* reactor swirl */
        break;

    case FULLSTADIUM:
        stadium_count++;
        if (!(sim_clock & 7)) draw_stadium_tiles(STADIUM);   /* game over, back to empty */
        break;

    case STADIUM:
        stadium_count++;
        if (!(sim_clock & 0xf)) draw_zone_area(STADIUM, 4);
        if (powered && !(sim_clock & 0x1f)) {            /* kick off a football game */
            draw_stadium_tiles(FULLSTADIUM);
            map_col_ptrs[sim_x + 1][sim_y]     = FOOTBALL_TOP;     /* upper field cell */
            map_col_ptrs[sim_x + 1][sim_y + 1] = FOOTBALL_BOTTOM;  /* lower field cell */
        }
        break;

    case POLICESTATION:
        station_count_police++;
        if (!(sim_clock & 7)) draw_zone_area(POLICESTATION, 3);
        if (powered)
            effect = police_effect;
        else
            effect = police_effect >> 1;                 /* unpowered = half strength */
        if (find_perimeter_road() == 0) effect >>= 1;    /* no road access = half again */
        COVERAGE(g_police_map, sim_x >> 3, sim_y >> 3) += effect;
        break;

    case FIRESTATION:
        fire_station_count++;
        if (!(sim_clock & 7)) draw_zone_area(FIRESTATION, 3);
        if (powered)
            effect = fire_effect;
        else
            effect = fire_effect >> 1;                   /* unpowered = half strength */
        if (find_perimeter_road() == 0) effect >>= 1;    /* no road access = half again */
        COVERAGE(g_fire_map, sim_x >> 3, sim_y >> 3) += effect;
        break;

    case POWERPLANT:
        coal_plant_count++;
        if (!(sim_clock & 0xf)) draw_zone_area(POWERPLANT, 4);
        stack_push_power();                              /* seed the power flood */
        special_anim_tiles_draw(sim_x, sim_y);
        break;

    case AIRPORT:
        airport_count++;
        if (!(sim_clock & 7)) draw_zone_area(AIRPORT, 6);
        if (powered) {
            if ((map_col_ptrs[sim_x + 1][sim_y - 1] & TILE_TYPEMASK) == RADAR)
                map_col_ptrs[sim_x + 1][sim_y - 1] = RADAR_ANIM;     /* start it spinning */
        } else
            map_col_ptrs[sim_x + 1][sim_y - 1] = RADAR_STATIC;       /* radar dish idle */
        if (powered)
            gen_airport_sprites();
        break;

    case PORT:
        seaport_count++;
        if (!(sim_clock & 7)) draw_zone_area(PORT, 4);
        if (g_frame_sprite[4] == 0 && powered)           /* slot 4 = ship */
            spawn_ship();
        break;
    }
}

/* Wipe the 128x80 four-plane graph bitmap to its empty background.  Each 8-byte group is
   one 16-pixel span across the 4 interleaved planes (planes 0,1,3 = 0xffff, plane 2 = 0),
   i.e. a solid colour-11 fill; 640 groups cover all 5120 bytes. */
void draw_stadium_tiles(base_tile)
register TILE_TYPE base_tile;           /* d3, stepped in place as the tile number */
{
    register int x, y;                  /* both are reused as the loop counters */
    register TILE_TYPE *p, *q;

    base_tile -= 5;
    x = sim_x - 1;
    y = sim_y - 1;
    p = &map_col_ptrs[x][y];

    /* Outer over y walking rows, inner over x walking columns - the tile
       number runs along x, not along y. */
    y = 4;
    while (y-- != 0) {
        x = 4;
        q = p;
        while (x-- != 0) {
            *q = base_tile++ + (TILE_POWERED | TILE_CONDUCT | TILE_BURNABLE);
            q += 100;                   /* next column */
        }
        p++;                            /* next row */
    }

    map_col_ptrs[sim_x][sim_y] |= TILE_POWERED | TILE_ZONE;   /* centre stays a powered zone */
}

/* Set the rectangle that clip_draw_line / outcode clip against.  The original stores each
   x/y pair with a single long move (g_xmin_clip+g_ymin_clip, then g_clip_xmax+g_ymax_clip);
   the four short writes below are equivalent. */
/* Airport per-tick: occasionally launch an airplane (1-in-5), else occasionally a helicopter. */
void gen_airport_sprites()
{
    if (sim_rand(5) == 0)
        airplane_generate(sim_x, sim_y);
    else if (sim_rand(6) == 0)
        helicopter_generate(sim_x, sim_y);
}

/* Update the four animated smoke/glow tiles around a power plant at (x,y). */
void special_anim_tiles_draw(x, y)
register int x;
register int y;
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

    register short *pdx = powerplant_anim_dx;        /* a3 */
    register short *pdy = powerplant_anim_dy;        /* a4 */
    register int i;                                  /* d5 */

    for (i = 0; i < 4; i++)
        map_col_ptrs[pdx[i] + x][pdy[i] + y] =
            powerplant_anim_tile[i] + (TILE_POWERED | TILE_CONDUCT | TILE_ANIM);
}

/* Move/redraw the dashed rubber-band box that shows the current tool footprint on the
   map, snapped to the 8px grid and clipped to the map view. */
void do_meltdown(x, y)
register short x;
register short y;
{
    TILE_TYPE tile;
    register short tx, ty, i;
    register TILE_TYPE *p, *q;

    g_frame_sprite[7] = 1;
    g_x_sprite[7] = x << 3;
    g_y_sprite[7] = y << 3;

    p = &map_col_ptrs[x - 1][y];
    p--;
    tx = 4;                                              /* 4x4 fire core */
    while (tx-- != 0) {
        ty = 4;
        q = p;
        while (ty-- != 0)
            *q++ = (TILE_ANIM | FIRE | sim_rand(3));
        p += 100;
    }

    for (i = 0; i < 200; i++) {                          /* scatter fallout */
        if ((i & 0x1f) == 0x1f) task_yield(0L);
        tx = x - 20 + sim_rand(40);
        ty = y - 15 + sim_rand(30);
        if (tx >= 0 && tx <= 118 && ty >= 0 && ty <= 98) {
            q = &map_col_ptrs[tx][ty];
            tile = *q;
            if (!(tile & TILE_ZONE) &&
                ((tile & TILE_BURNABLE) || tile == DIRT))
                *q = RADIATION_TILE;
        }
    }
    g_x_message = x;
    g_y_message = y;
    set_message(MSG_NOTICE_MELTDOWN);
}

/* Flash the map at the current notice location for ~250 ticks (the "go-to" attention
   blink), then restore the view. */
void draw_zone_area(base_tile, size)
register TILE_TYPE base_tile;            /* d3, stepped in place */
register int size;                       /* d4 */
{
    register int x, y;                   /* reused as the two countdowns */
    register TILE_TYPE *p, *q;

    base_tile -= size + 1;
    x = sim_x - 1;
    y = sim_y - 1;
    p = &map_col_ptrs[x][y];

    y = size;
    while (y-- != 0) {
        x = size;
        q = p;
        while (x-- != 0) {
            if (!(*q & TILE_TYPEMASK))       /* only fill empty ground */
                *q = base_tile + (TILE_CONDUCT | TILE_BURNABLE);
            base_tile++;
            q += 100;                        /* next column */
        }
        p++;                                 /* next row */
    }
}

/* Stamp a service/special zone's building tiles into the size x size block around the
   zone centre, numbering them sequentially, over any empty tiles only. */

/* Stamp the 4x4 stadium tiles (switching between the empty and match-in-progress
   graphics) and mark the centre powered.  The per-tile word carries its animation/power
   flags; the -0x2000 adjustment folds them in (16-bit wrap). */
void box_map_view_draw(rect)
register GRECT *rect;
{
    static short unused_conn_flags_table[17] = {
    8, 8, 8, 8, 8, 8, 24, 24, 24, 24, 24, 32, 32, 32, 48, 32,
    8
};

    register GRECT *box = &g_vie2_rect;

    erase_map_view_box();
    box->g_x = rect->g_x & 0xfff8;
    box->g_y = rect->g_y & 0xfff8;
    box->g_w = unused_conn_flags_table[g_tool];          /* tool footprint (px) */
    box->g_h = box->g_w;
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
register short *pt;
{
    register GRECT *box = &g_box_rect_cursor;
    register GRECT *clip = &g_win1_clip_rect;

    erase_editor_cursor_box();
    box->g_x = pt[0] + clip->g_x;
    box->g_y = pt[1] + clip->g_y;
    box->g_w = g_map_view_w;
    box->g_h = g_map_view_h;
    if (rect_to_bounds_clip(&box->g_x, &clip->g_x) != NO) {
        g_map_cursor = box->g_x - clip->g_x;                            /* sync main view origin */
        g_map_view_y = box->g_y - clip->g_y;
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
register short *rect;
register short *bounds;
{
    GRECT clipped = *(GRECT *)rect;

    if (rc_intersect((GRECT *)bounds, &clipped) == NO)
        return NO;
    if (rect_equal((GRECT *)rect, &clipped) == NO) {     /* partly outside: slide it inside */
        rect[0] -= rect[2] - clipped.g_w;
        rect[1] -= rect[3] - clipped.g_h;
    }
    return YES;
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

void set_blit_source(src, row_shift, row_bytes)
register byte *src;
short row_shift;
register long row_bytes;
{

    g_draw_dst_base  = src;
    g_row_shift_draw = row_shift;
    g_row_bytes_draw = row_bytes;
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
            y1 += (short)((long)(y2 - y1) * (g_xmin_clip - x1) / (x2 - x1));
            x1 = g_xmin_clip;
        } else if (c1 & 2) {                         /* top */
            x1 += (short)((long)(x2 - x1) * (g_ymin_clip - y1) / (y2 - y1));
            y1 = g_ymin_clip;
        } else if (c1 & 4) {                         /* right */
            y1 += (short)((long)(y2 - y1) * (g_clip_xmax - x1) / (x2 - x1));
            x1 = g_clip_xmax;
        } else if (c1 & 8) {                         /* bottom */
            x1 += (short)((long)(x2 - x1) * (g_ymax_clip - y1) / (y2 - y1));
            y1 = g_ymax_clip;
        }
        c1 = outcode(x1, y1);
    }
    draw_line(x1, y1, x2, y2, color);
}

void set_graph_clip_rect(xmin, ymin, xmax, ymax)
short xmin;
short ymin;
short xmax;
short ymax;
{
    g_xmin_clip = xmin;
    g_ymin_clip = ymin;
    g_clip_xmax = xmax;
    g_ymax_clip = ymax;
}

/* 4 KB LZSS ring buffer @0x87138 - the minimap scratch bitmap, reused. */
#define LZSS_RING  ((byte *)g_minimap_bitmap)

void decompress_init_lzss(src, nbytes)
register void *src;
short nbytes;
{
    short i;

    for (i = 0; i < 0xfee; i++)                  /* fill N - F = 4096 - 18 = 4078 bytes with ' ' */
        LZSS_RING[i] = 0x20;
    g_ring_pos_lzss  = 0xfee;
    g_flags_lzss     = 0;
    g_state_lzss     = 0;
    g_lzss_src       = (byte *)src;
    g_avail_lzss     = nbytes;
}

long lzss_decompress(dst, nbytes)
register byte *dst;
register int nbytes;
{
    static short lzss_match_left;                    /* remaining match bytes (original: register D5) */
    static short g_lzss_match_char;
    static short g_lzss_match_len;

    long  count = 0;
    uint  flags = (unsigned short)g_flags_lzss;  /* bit-buffer; the 0xFF00 high byte is the counter */
    short r     = g_ring_pos_lzss;               /* ring write position */
    short pos   = g_lzss_match_len;              /* match read position (see note above) */
    short c     = g_lzss_match_char;             /* current byte */
    short left  = lzss_match_left;               /* remaining match count */
    byte *src   = g_lzss_src;

    switch (g_state_lzss) {                       /* resume where the previous call paused */
    case 1: goto need_flag;
    case 2: goto do_literal;
    case 3: goto match_lo;
    case 4: goto match_hi;
    case 5: goto match_next;
    }

  next_bit:                                       /* consume one literal/back-reference flag bit */
    flags = flags >> 1;
    if ((flags & 0x100) == 0) {                   /* 8 bits used up: fetch a fresh flag byte */
      need_flag:
        if (--g_avail_lzss < 0) { g_state_lzss = 1; goto pause; }
        flags = (*src++ & 0xff) | 0xff00;
    }
    if ((flags & 1) == 0) goto match_lo;          /* 1 = literal, 0 = back-reference */

  do_literal:
    if (--g_avail_lzss < 0) { g_state_lzss = 2; goto pause; }
    c = *src++;
    *dst++ = (byte)c;
    LZSS_RING[r] = (byte)c;
    r = (r + 1) & 0xfff;
    count++;
    if (--nbytes == 0) { g_state_lzss = 0; goto pause; }
    goto next_bit;

  match_lo:
    if (--g_avail_lzss < 0) { g_state_lzss = 3; goto pause; }
    pos = *src++ & 0xff;                          /* low 8 bits of the 12-bit position */
  match_hi:
    if (--g_avail_lzss < 0) { g_state_lzss = 4; goto pause; }
    c = *src++ & 0xff;                            /* high nibble -> position, low nibble -> length */
    pos = pos | ((c & 0xf0) << 4);
    left = (c & 0x0f) + 2;                        /* copy left + 1 bytes total */
  match_copy:                                     /* emit one byte from the ring back-reference */
    c = LZSS_RING[pos];
    pos = (pos + 1) & 0xfff;
    *dst++ = (byte)c;
    LZSS_RING[r] = (byte)c;
    r = (r + 1) & 0xfff;
    count++;
    if (--nbytes == 0) { g_state_lzss = 5; goto pause; }
  match_next:                                     /* the original's `dbf D5` point (state-5 resume) */
    if (left-- != 0) goto match_copy;
    goto next_bit;

  pause:
    g_flags_lzss      = (short)flags;
    g_ring_pos_lzss   = r;
    g_lzss_match_len  = pos;
    g_lzss_match_char = c;
    lzss_match_left   = left;
    g_lzss_src        = src;
    return count;
}

short buffile_open(path)
char *path;
{
    g_buffile_handle = Fopen(path, 0);                   /* open for reading */
    if (g_buffile_handle <= 0)
        return 0;
    decompress_init_lzss(g_graph_bitmap, 0);             /* stage compressed data in g_graph_bitmap */
    return 1;
}

short read_buffile(buf, len)
register void *buf;
register long len;
{
    long done = 0;

    if (g_avail_lzss > 0)                                /* decompress what is already staged */
        done = lzss_decompress(buf, (short)len);
    while (done < len) {                                 /* ran dry: refill from the file */
        g_lzss_src = g_graph_bitmap;
        g_avail_lzss = Fread(g_buffile_handle, 0x1388L, g_graph_bitmap);   /* refill: 5000 bytes */
        if (g_avail_lzss <= 0)
            break;                                       /* end of file */
        done += lzss_decompress((char *)buf + done, (short)(len - done));
    }
    return done;
}

/* Close the buffered input file. */
void close_buffile()
{
    Fclose(g_buffile_handle);
}
