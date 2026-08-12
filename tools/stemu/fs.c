/* fs.c - GEMDOS drive/path/handle/DTA layer mapped onto the host filesystem.
 *
 * GEMDOS paths ("C:\SRC\FOO.C") are translated to host paths under a mapped
 * root directory.  Lookups are case-insensitive because GEMDOS is, while the
 * host may not be.
 */

#include "stemu.h"

#include <ctype.h>
#include <dirent.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>

/* ------------------------------------------------------------------ */
/* time conversion                                                     */
/* ------------------------------------------------------------------ */

static void pack_tm(const struct tm *tmv, uint16_t *tw, uint16_t *dw)
{
    int year = tmv->tm_year + 1900 - 1980;

    if (year < 0)
        year = 0;
    if (year > 127)
        year = 127;
    *tw = (uint16_t)((tmv->tm_hour << 11) | (tmv->tm_min << 5) | (tmv->tm_sec / 2));
    *dw = (uint16_t)((year << 9) | ((tmv->tm_mon + 1) << 5) | tmv->tm_mday);
}

void fs_now(uint16_t *tw, uint16_t *dw)
{
    time_t now = time(0);
    struct tm tmv;

    *tw = 0;
    *dw = 0;
    if (localtime_r(&now, &tmv))
        pack_tm(&tmv, tw, dw);
}

void fs_stat_times(const char *hostpath, uint16_t *tw, uint16_t *dw)
{
    struct stat st;
    struct tm tmv;

    *tw = 0;
    *dw = 0;
    if (stat(hostpath, &st) != 0)
        return;
    if (localtime_r(&st.st_mtime, &tmv))
        pack_tm(&tmv, tw, dw);
}

/* ------------------------------------------------------------------ */
/* case-insensitive host lookup                                        */
/* ------------------------------------------------------------------ */

static int ci_child(const char *dir, const char *name, char *out, size_t outsz)
{
    struct stat st;
    DIR *dp;
    struct dirent *de;

    if (snprintf(out, outsz, "%s/%s", dir, name) >= (int)outsz)
        return 0;
    if (stat(out, &st) == 0)
        return 1;

    dp = opendir(dir);
    if (!dp)
        return 0;
    while ((de = readdir(dp)) != 0) {
        if (strcasecmp(de->d_name, name) == 0) {
            snprintf(out, outsz, "%s/%s", dir, de->d_name);
            closedir(dp);
            return 1;
        }
    }
    closedir(dp);
    return 0;
}

/* ------------------------------------------------------------------ */
/* path resolution                                                     */
/* ------------------------------------------------------------------ */

static int split_drive(Machine *m, const char **p, int *drive)
{
    const char *s = *p;

    if (s[0] && s[1] == ':') {
        int d = toupper((unsigned char)s[0]) - 'A';
        if (d < 0 || d >= MAX_DRIVES)
            return EPTHNF;
        *drive = d;
        *p = s + 2;
    } else {
        *drive = m->cur_drive;
    }
    if (!m->drive_root[*drive])
        return EPTHNF;
    return E_OK;
}

/* Build the absolute GEMDOS path (still using '\') for `gpath`. */
static int abs_gemdos(Machine *m, const char *gpath, int *drive, char *abs, size_t abssz)
{
    const char *p = gpath;
    int rc = split_drive(m, &p, drive);

    if (rc != E_OK)
        return rc;

    if (*p == '\\' || *p == '/') {
        if (snprintf(abs, abssz, "%s", p) >= (int)abssz)
            return EPTHNF;
    } else {
        const char *cur = m->cur_path[*drive];
        const char *sep = (cur[0] && cur[strlen(cur) - 1] != '\\') ? "\\" : "";
        if (snprintf(abs, abssz, "%s%s%s", cur, sep, p) >= (int)abssz)
            return EPTHNF;
    }
    return E_OK;
}

/* Walk `abs` component by component under the drive root.  If `keep_last` is
 * set the final component is returned in `last` instead of being resolved. */
static int walk(Machine *m, int drive, const char *abs, char *out, size_t outsz,
                int for_create, int keep_last, char *last, size_t lastsz)
{
    char work[PATHMAX];
    char cur[PATHMAX];
    char *save = 0;
    char *tok;
    char *comps[64];
    int ncomp = 0, i;

    if (snprintf(work, sizeof work, "%s", abs) >= (int)sizeof work)
        return EPTHNF;

    for (tok = strtok_r(work, "\\/", &save); tok; tok = strtok_r(0, "\\/", &save)) {
        if (strcmp(tok, ".") == 0)
            continue;
        if (strcmp(tok, "..") == 0) {
            if (ncomp > 0)
                ncomp--;
            continue;
        }
        if (ncomp >= (int)(sizeof comps / sizeof comps[0]))
            return EPTHNF;
        comps[ncomp++] = tok;
    }

    if (keep_last) {
        if (ncomp == 0) {
            snprintf(last, lastsz, "%s", "*.*");
        } else {
            snprintf(last, lastsz, "%s", comps[--ncomp]);
        }
    }

    if (snprintf(cur, sizeof cur, "%s", m->drive_root[drive]) >= (int)sizeof cur)
        return EPTHNF;

    for (i = 0; i < ncomp; i++) {
        char next[PATHMAX];
        int islast = (i == ncomp - 1);
        if (!ci_child(cur, comps[i], next, sizeof next)) {
            if (islast && for_create && !keep_last) {
                if (snprintf(next, sizeof next, "%s/%s", cur, comps[i]) >= (int)sizeof next)
                    return EPTHNF;
            } else {
                return islast ? EFILNF : EPTHNF;
            }
        }
        memcpy(cur, next, sizeof cur);
    }

    if (snprintf(out, outsz, "%s", cur) >= (int)outsz)
        return EPTHNF;
    return E_OK;
}

int fs_resolve(Machine *m, const char *gpath, char *out, size_t outsz, int for_create)
{
    char abs[PATHMAX];
    int drive, rc;

    rc = abs_gemdos(m, gpath, &drive, abs, sizeof abs);
    if (rc != E_OK)
        return rc;
    return walk(m, drive, abs, out, outsz, for_create, 0, 0, 0);
}

/* Resolve everything but the final component; return that component in `last`. */
static int fs_resolve_dir(Machine *m, const char *gpath, char *out, size_t outsz,
                          char *last, size_t lastsz)
{
    char abs[PATHMAX];
    int drive, rc;

    rc = abs_gemdos(m, gpath, &drive, abs, sizeof abs);
    if (rc != E_OK)
        return rc;
    return walk(m, drive, abs, out, outsz, 0, 1, last, lastsz);
}

/* ------------------------------------------------------------------ */
/* handles                                                             */
/* ------------------------------------------------------------------ */

int fs_new_handle(Machine *m)
{
    int i;

    for (i = FIRST_FILE_HANDLE; i < MAX_HANDLES; i++)
        if (!m->handles[i].used)
            return i;
    return ENHNDL;
}

/* ------------------------------------------------------------------ */
/* 8.3 wildcard matching                                               */
/* ------------------------------------------------------------------ */

static void to83(const char *s, char out[12])
{
    int i = 0;

    memset(out, ' ', 11);
    out[11] = 0;

    while (*s && *s != '.' && i < 8) {
        if (*s == '*') {
            while (i < 8)
                out[i++] = '?';
            break;
        }
        out[i++] = (char)toupper((unsigned char)*s);
        s++;
    }
    while (*s && *s != '.')
        s++;
    if (*s == '.')
        s++;

    i = 0;
    while (*s && i < 3) {
        if (*s == '*') {
            while (i < 3)
                out[8 + i++] = '?';
            break;
        }
        out[8 + i++] = (char)toupper((unsigned char)*s);
        s++;
    }
}

static int match83(const char pat[12], const char name[12])
{
    int i;

    for (i = 0; i < 11; i++)
        if (pat[i] != '?' && pat[i] != name[i])
            return 0;
    return 1;
}

/* ------------------------------------------------------------------ */
/* Fsfirst / Fsnext                                                    */
/* ------------------------------------------------------------------ */

DtaSearch *fs_search_find(Machine *m, uint32_t dta)
{
    DtaSearch *s;

    for (s = m->searches; s; s = s->next)
        if (s->dta == dta)
            return s;
    return 0;
}

void fs_search_drop(Machine *m, uint32_t dta)
{
    DtaSearch **pp = &m->searches;

    while (*pp) {
        if ((*pp)->dta == dta) {
            DtaSearch *s = *pp;
            *pp = s->next;
            free(s->names);
            free(s);
            return;
        }
        pp = &(*pp)->next;
    }
}

/* Fill the DTA from entry `pos` of the search; return 0 or EFILNF. */
static int emit_entry(Machine *m, DtaSearch *s)
{
    char host[PATHMAX];
    struct stat st;
    uint16_t t, d;
    const char *nm;
    int i;

    if (s->pos >= s->count)
        return EFILNF;
    nm = s->names[s->pos++];

    snprintf(host, sizeof host, "%s/%s", s->dir, nm);
    if (stat(host, &st) != 0)
        return EFILNF;

    fs_stat_times(host, &t, &d);

    m68k_wr8(&m->cpu, s->dta + 21, S_ISDIR(st.st_mode) ? 0x10 : 0x00);
    m68k_wr16(&m->cpu, s->dta + 22, t);
    m68k_wr16(&m->cpu, s->dta + 24, d);
    m68k_wr32(&m->cpu, s->dta + 26, (uint32_t)st.st_size);
    for (i = 0; i < 14; i++)
        m68k_wr8(&m->cpu, s->dta + 30 + (uint32_t)i,
                 (uint32_t)(i < (int)strlen(nm) ? toupper((unsigned char)nm[i]) : 0));
    return E_OK;
}

int fs_fsfirst(Machine *m, const char *gpath, int attr)
{
    char dir[PATHMAX], lastc[PATHMAX], pat[12], nm83[12];
    DIR *dp;
    struct dirent *de;
    DtaSearch *s;
    int rc;

    rc = fs_resolve_dir(m, gpath, dir, sizeof dir, lastc, sizeof lastc);
    if (rc != E_OK)
        return rc;

    to83(lastc, pat);

    fs_search_drop(m, m->dta);
    s = calloc(1, sizeof *s);
    s->dta = m->dta;
    snprintf(s->dir, sizeof s->dir, "%s", dir);
    memcpy(s->pat, pat, sizeof pat);
    s->attr = attr;
    s->next = m->searches;
    m->searches = s;

    dp = opendir(dir);
    if (!dp)
        return EPTHNF;
    while ((de = readdir(dp)) != 0) {
        struct stat st;
        char host[PATHMAX];
        int isdir;

        if (strcmp(de->d_name, ".") == 0 || strcmp(de->d_name, "..") == 0)
            continue;
        if (strlen(de->d_name) > 12)
            continue; /* not representable as an 8.3 GEMDOS name */

        snprintf(host, sizeof host, "%s/%s", dir, de->d_name);
        if (stat(host, &st) != 0)
            continue;
        isdir = S_ISDIR(st.st_mode);
        if (isdir && !(attr & 0x10))
            continue;

        to83(de->d_name, nm83);
        if (!match83(pat, nm83))
            continue;

        s->names = realloc(s->names, (size_t)(s->count + 1) * 16);
        snprintf(s->names[s->count], 16, "%s", de->d_name);
        s->count++;
    }
    closedir(dp);

    return emit_entry(m, s);
}

int fs_fsnext(Machine *m)
{
    DtaSearch *s = fs_search_find(m, m->dta);

    if (!s)
        return EFILNF;
    return emit_entry(m, s);
}
