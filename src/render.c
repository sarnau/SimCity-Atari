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
