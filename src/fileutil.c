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

BOOL file_selector(ext, path, title)
register char *path;
register char *ext;
char *title;
{
    char  ffile[13];        /* selected name (8.3)                     */
    char  fpath[64];        /* directory + "*.ext" wildcard            */
    short fbutton;          /* selector exit button: 0 = cancel        */
    short i, n;

    ffile[0] = '\0';
    fpath[0] = '\0';
    if (path[0] != '\0') {                     /* seed the selector from the given path */
        strupr(path);
        split_path(path, fpath, ffile, ext);
    }
    if (fpath[0] == '\0')                       /* no directory yet: default for this ext */
        build_fsel_path(fpath, ext);

    fsel_exinput(fpath, ffile, &fbutton, title);
    all_windows_redraw();                       /* the selector covered our windows */
    if (fbutton == 0)
        return NO;

    strcpy(path, fpath);                        /* fpath looks like "A:\DIR\*.EXT" */
    for (i = 0; path[i] != '\0' && path[i] != '*'; i++)
        ;
    path[i - 1] = '\0';                         /* drop "*.EXT" and its trailing '\' */
    strcat(path, "\\");
    strcat(path, ffile);                        /* append the chosen file name */

    for (n = strlen(path); n != 0 && path[n - 1] != '.'; n--)   /* locate the extension dot */
        ;
    if (n == 0) {                               /* no '.' : add ".EXT" */
        strcat(path, ".");
        strcat(path, ext);
    } else {
        strcpy(path + n, ext);                  /* force the extension to <ext> */
    }
    return YES;
}

/* Read `len` decompressed bytes into `buf`, refilling the staging buffer (g_graph_bitmap, 5000
   bytes at a time via Fread) whenever the LZSS decompressor runs dry.  Returns the number of
   bytes produced (short of `len` only at end-of-file). */
void split_path(path, dir, name, ext)
register char *path;
char *dir;
register char *name;
char *ext;
{
    register short i, sep;

    for (i = strlen(path); i != 0 && path[i - 1] != '\\' && path[i - 1] != ':'; i--)
        ;
    if (i == 0) {                          /* no separator: the whole path is the name */
        strcpy(name, path);
        return;
    }
    sep = i;                               /* i = index one past the '\' or ':' */
    strcpy(name, path + sep);
    for (i = 0; i < sep; i++)              /* dir = path up to and including the separator */
        dir[i] = path[i];
    strcpy(dir + sep, "*.");
    strcat(dir, ext);
}

/* Build a "<cwd>*.<ext>" wildcard path for the file selector. */
void build_fsel_path(path, ext)
char *path;
char *ext;
{
    get_cwd(path);
    strcat(path, "*.");
    strcat(path, ext);
}


/* Save the current city.  With no name, prompt via the file selector (defaulting to the
   city name, spaces stripped, + ".CTY").  Returns 1 on success. */
