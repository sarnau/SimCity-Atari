/*
 * fileutil.c - File-selector and path plumbing  (Track B reconstruction)
 *
 * The GEMDOS file helpers (dos_open @0x311bc, dos_create @0x311f4), the alert wrapper
 * file_error_alert @0x3122c and the fsel_exinput front end file_selector @0x31262 with its
 * two helpers split_path @0x31382 / build_fsel_path @0x31426 form one translation unit:
 * save_city and load_city reach file_selector and dos_create with jsr, not bsr, which is
 * only possible across units.  Sozobon C: int = 16-bit.
 */
#include "../include/simcity.h"


/* The commons this object owns, in the order the shipped binary allocates them.
   Sozobon LD gives a common its address where it is FIRST MENTIONED, and a module
   emits its own commons ahead of every symbol it references - so a definition here,
   in address order, is what puts this run where the original has it.  In data_bss.c
   (the last object) they would have been ordered by whoever referenced them first. */
short g_ev_key;
short g_ev_clicks;
short g_ev_kstate;
short g_ev_mbutton;
short g_ev_mouse_x;
short g_mouse_y_ev;
BOOL g_is_pal;
long g_vbl_ticks;

/* Fopen the file, retrying for as long as the user answers the error alert. */
short dos_open(name)
char *name;
{
    short h;                                     /* -2 */

    for (;;) {
        h = gemdos(0x3D, name, 0);               /* Fopen, read */
        if (h >= 0) return h;
        if (file_error_alert(h) == 0) return -1;
    }
}

/* Fcreate, with the same retry. */
short dos_create(name)
char *name;
{
    short h;                                     /* -2 */

    for (;;) {
        h = gemdos(0x3C, name, 0);               /* Fcreate */
        if (h >= 0) return h;
        if (file_error_alert(h) == 0) return -1;
    }
}

/* Show the AES error box for a GEMDOS error code.  Codes above -50 are GEMDOS's own
   and map onto the AES numbering as -(err + 31); the rest are already AES codes. */
short file_error_alert(err)
short err;
{
    graf_mouse(ARROW, 0L);
    if (err > -50) {
        err += 31;                               /* compound: in-place addi */
        err = -err;                              /* and the negate through d0 */
    }
    return form_error(err);
}

BOOL file_selector(ext, path, title)
char *ext;
register char *path;
char *title;
{
    short fbutton;          /* selector exit button: 0 = cancel        */
    char  fpath[64];        /* directory + "*.ext" wildcard            */
    char  ffile[13];        /* selected name (8.3)                     */
    register short i;

    ffile[0] = '\0';
    fpath[0] = '\0';
    if (path[0] != '\0') {                     /* seed the selector from the given path */
        strupr(path);
        split_path(path, fpath, ffile, ext);
    }
    if (fpath[0] == '\0')                      /* no directory yet: default for this ext */
        build_fsel_path(fpath, ext);

    fsel_exinput(fpath, ffile, &fbutton, title);
    all_windows_redraw();                       /* the selector covered our windows */
    /* Nested: the one "return NO" sits at the end, after the whole body. */
    if (fbutton != 0) {
        strcpy(path, fpath);                        /* fpath looks like "A:\DIR\*.EXT" */
        for (i = 0; path[i] != '\0' && path[i] != '*'; i++)
            ;
        path[i - 1] = '\0';                         /* drop "*.EXT" and its trailing '\' */
        strcat(path, "\\");
        strcat(path, ffile);                        /* append the chosen file name */

        i = strlen(path);
        while (i-- != 0 && path[i] != '.')           /* locate the extension dot */
            ;
        if (i == -1) {                              /* no '.' : add ".EXT" */
            strcat(path, ".");
            strcat(path, ext);
        } else
            strcpy(path + i + 1, ext);              /* force the extension to <ext> */
        return YES;
    }
    return NO;
}

/* Read `len` decompressed bytes into `buf`, refilling the staging buffer (g_graph_bitmap, 5000
   bytes at a time via Fread) whenever the LZSS decompressor runs dry.  Returns the number of
   bytes produced (short of `len` only at end-of-file). */
void split_path(path, dir, name, ext)
register char *path;                     /* a3 */
char *dir;
char *name;
char *ext;
{
    register short i;                    /* d3 - index of the separator, -1 if none */
    register short j;                    /* d4 */
    register char *p;                    /* a4 */
    register char *q;                    /* a5 */

    i = strlen(path);
    while (i-- != 0 && path[i] != '\\' && path[i] != ':')
        ;
    if (i == -1) {                       /* no separator: the whole path is the name */
        strcpy(name, path);
        return;
    }
    strcpy(name, &path[i + 1]);
    p = path;
    q = dir;
    j = 0;
    while (j++ < i + 1)                  /* dir = path up to and including the separator */
        *q++ = *p++;
    strcpy(&dir[i + 1], "*.");
    strcat(dir, ext);
}

/* Build a "<cwd>*.<ext>" wildcard path for the file selector. */
void build_fsel_path(path, ext)
register char *path;                             /* a3 */
char *ext;
{
    get_cwd(path);
    strcat(path, "*.");
    strcat(path, ext);
}


/* Save the current city.  With no name, prompt via the file selector (defaulting to the
   city name, spaces stripped, + ".CTY").  Returns 1 on success. */

/* "X:\<path>\" for the current drive and directory. */
void get_cwd(buf)
register char *buf;                                                         /* a3 */
{
    buf[0] = 'A' + (short)gemdos(0x19);                                     /* Dgetdrv */
    buf[1] = ':';
    gemdos(0x47, &buf[2], 0);                                               /* Dgetpath cur */
    strcat(buf, "\\");
}
