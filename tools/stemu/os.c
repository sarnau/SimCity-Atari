/* os.c - GEMDOS / BIOS / XBIOS trap handlers.
 *
 * The dLibs crt0 dispatchers pop their own return address before executing the
 * trap, so at trap time A7 points at the function-number word with the
 * arguments following.  The crt0's inline Mshrink/Pterm traps have the same
 * shape.  No supervisor mode or exception frame is involved.
 */

#include "stemu.h"

#include <ctype.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

char *mem_cstr(Machine *m, uint32_t addr, char *buf, size_t bufsz)
{
    size_t i;

    for (i = 0; i + 1 < bufsz; i++) {
        uint8_t c = (uint8_t)m68k_rd8(&m->cpu, addr + (uint32_t)i);
        if (!c)
            break;
        buf[i] = (char)c;
    }
    buf[i] = 0;
    return buf;
}

/* ---- argument readers -------------------------------------------- */

static uint16_t argw(Machine *m, uint32_t *p)
{
    uint16_t v = (uint16_t)m68k_rd16(&m->cpu, *p);
    *p += 2;
    return v;
}

static uint32_t argl(Machine *m, uint32_t *p)
{
    uint32_t v = m68k_rd32(&m->cpu, *p);
    *p += 4;
    return v;
}

/* ---- console ------------------------------------------------------ */

/* The tools drive the Atari console as a VT52 terminal.  In practice the only
 * sequence the toolchain emits is ESC 'v' (wrap on), once per hcc run, but the
 * whole VT52 set is recognised so nothing ever leaks through as stray letters.
 * Parameterised sequences: ESC 'Y' takes two bytes, ESC 'b'/'c' take one.
 * -E turns the filter off and passes the byte stream through untouched. */
static void con_putc(Machine *m, FILE *fp, int c)
{
    if (m->raw_console) {
        putc(c, fp);
        return;
    }
    switch (m->vt52) {
    case 0:
        if (c == 0x1B) {
            m->vt52 = 1;
            return;
        }
        putc(c, fp);
        return;
    case 1: /* just saw ESC */
        if (c == 'Y')
            m->vt52 = 3; /* row and column bytes follow */
        else if (c == 'b' || c == 'c')
            m->vt52 = 2; /* one colour byte follows */
        else
            m->vt52 = 0; /* single-character sequence */
        return;
    case 3: /* first of two parameter bytes */
        m->vt52 = 2;
        return;
    default: /* last parameter byte */
        m->vt52 = 0;
        return;
    }
}

static int is_console(FILE *fp)
{
    return fp == stdout || fp == stderr;
}

static void con_out(Machine *m, int c)
{
    con_putc(m, stdout, c);
}

static int con_in(Machine *m)
{
    int c = getchar();

    (void)m;
    return c == EOF ? 0 : c;
}

/* ---- handle helpers ----------------------------------------------- */

/* Standard GEMDOS handles: 0 stdin, 1 stdout, 2 stderr (AUX on real TOS,
 * mapped to host stderr so compiler diagnostics are not silently discarded),
 * 3 printer. */
/* GEMDOS exposes the character devices as NEGATIVE handles: -1 CON:, -2 AUX:, -3 PRN:
   (in addition to the 0..2 std handles).  TOS programs - notably Sozobon `ld` - write
   status/error text to CON: via handle -1, so these must resolve to the console. */
#define IS_STD_HANDLE(h) ((h) >= -3 && (h) <= 3)

static FILE *std_stream(int h)
{
    switch (h) {
    case 0: return stdin;
    case 1: return stdout;
    case 2: return stderr;
    case 3: return stdout;
    case -1: return stdout;   /* CON: (write path; read maps to stdin at the call site) */
    case -2: return stderr;   /* AUX: */
    case -3: return stdout;   /* PRN: */
    default: return 0;
    }
}

static int handle_ok(Machine *m, int h)
{
    return h >= FIRST_FILE_HANDLE && h < MAX_HANDLES && m->handles[h].used;
}

/* ---- GEMDOS ------------------------------------------------------- */

static int32_t gemdos_call(Machine *m, uint16_t fn, uint32_t a)
{
    char buf[PATHMAX], host[PATHMAX];

    switch (fn) {

    case 0x02: /* Cconout */
        con_out(m, (int)(argw(m, &a) & 0xFF));
        return E_OK;

    case 0x09: { /* Cconws */
        uint32_t p = argl(m, &a);
        for (;;) {
            uint8_t c = (uint8_t)m68k_rd8(&m->cpu, p++);
            if (!c)
                break;
            con_out(m, c);
        }
        return E_OK;
    }

    case 0x0E: { /* Dsetdrv */
        int d = (int16_t)argw(m, &a);
        if (d >= 0 && d < MAX_DRIVES && m->drive_root[d])
            m->cur_drive = d;
        {
            int32_t map = 0, i;
            for (i = 0; i < MAX_DRIVES; i++)
                if (m->drive_root[i])
                    map |= 1 << i;
            return map;
        }
    }

    case 0x19: /* Dgetdrv */
        return m->cur_drive;

    case 0x43: { /* Fattrib: get/set file attributes.  Get returns a plain
                  * host-derived attribute byte; set is accepted and ignored. */
        uint32_t p = argl(m, &a);
        int wflag = (int16_t)argw(m, &a);
        (void)argw(m, &a); /* attrib */
        mem_cstr(m, p, buf, sizeof buf);
        if (fs_resolve(m, buf, host, sizeof host, 0) != E_OK)
            return EFILNF;
        if (wflag)
            return E_OK;
        {
            struct stat st;
            if (stat(host, &st) != 0)
                return EFILNF;
            return S_ISDIR(st.st_mode) ? 0x10 : 0x20;
        }
    }

    case 0x2A: { /* Tgetdate */
        uint16_t tw, dw;
        fs_now(&tw, &dw);
        return (int32_t)dw;
    }

    case 0x2C: { /* Tgettime */
        uint16_t tw, dw;
        fs_now(&tw, &dw);
        return (int32_t)tw;
    }

    case 0x1A: /* Fsetdta */
        m->dta = argl(m, &a);
        return E_OK;

    case 0x2F: /* Fgetdta */
        return (int32_t)m->dta;

    case 0x3B: { /* Dsetpath */
        uint32_t p = argl(m, &a);
        int drive = m->cur_drive;
        const char *s;
        mem_cstr(m, p, buf, sizeof buf);
        s = buf;
        if (s[0] && s[1] == ':') {
            drive = toupper((unsigned char)s[0]) - 'A';
            if (drive < 0 || drive >= MAX_DRIVES || !m->drive_root[drive])
                return EPTHNF;
            s += 2;
        }
        /* Verify the directory exists before committing to it. */
        if (fs_resolve(m, buf, host, sizeof host, 0) != E_OK)
            return EPTHNF;
        if (s[0] == '\\' || s[0] == '/') {
            snprintf(m->cur_path[drive], PATHMAX, "%s", s);
        } else {
            char tmp[PATHMAX];
            const char *cur = m->cur_path[drive];
            const char *sep = (cur[0] && cur[strlen(cur) - 1] != '\\') ? "\\" : "";
            snprintf(tmp, sizeof tmp, "%s%s%s", cur, sep, s);
            snprintf(m->cur_path[drive], PATHMAX, "%s", tmp);
        }
        return E_OK;
    }

    case 0x47: { /* Dgetpath */
        uint32_t p = argl(m, &a);
        int d = (int16_t)argw(m, &a);
        const char *s;
        size_t i;
        d = d ? d - 1 : m->cur_drive;
        if (d < 0 || d >= MAX_DRIVES || !m->drive_root[d])
            return EPTHNF;
        s = m->cur_path[d];
        for (i = 0; s[i]; i++)
            m68k_wr8(&m->cpu, p + (uint32_t)i, (uint8_t)s[i]);
        m68k_wr8(&m->cpu, p + (uint32_t)i, 0);
        return E_OK;
    }

    case 0x3C: { /* Fcreate */
        uint32_t p = argl(m, &a);
        int h;
        (void)argw(m, &a); /* attributes */
        mem_cstr(m, p, buf, sizeof buf);
        if (fs_resolve(m, buf, host, sizeof host, 1) != E_OK)
            return EPTHNF;
        h = fs_new_handle(m);
        if (h < 0)
            return h;
        m->handles[h].fp = fopen(host, "w+b");
        if (!m->handles[h].fp)
            return EACCDN;
        m->handles[h].used = 1;
        m->handles[h].owner = m->cur;
        snprintf(m->handles[h].path, PATHMAX, "%s", host);
        return h;
    }

    case 0x3D: { /* Fopen */
        uint32_t p = argl(m, &a);
        int mode = (int16_t)argw(m, &a);
        int h, rc;
        const char *fmode;
        mem_cstr(m, p, buf, sizeof buf);
        rc = fs_resolve(m, buf, host, sizeof host, 0);
        if (rc != E_OK)
            return rc;
        h = fs_new_handle(m);
        if (h < 0)
            return h;
        fmode = ((mode & 3) == 0) ? "rb" : "r+b";
        m->handles[h].fp = fopen(host, fmode);
        if (!m->handles[h].fp && (mode & 3) != 0)
            m->handles[h].fp = fopen(host, "rb"); /* read-only medium */
        if (!m->handles[h].fp)
            return EFILNF;
        m->handles[h].used = 1;
        m->handles[h].owner = m->cur;
        snprintf(m->handles[h].path, PATHMAX, "%s", host);
        return h;
    }

    case 0x3E: { /* Fclose */
        int h = (int16_t)argw(m, &a);
        if (IS_STD_HANDLE(h))
            return E_OK;                    /* closing a std/device handle is a no-op */
        if (!handle_ok(m, h))
            return EIHNDL;
        fclose(m->handles[h].fp);
        m->handles[h].used = 0;
        m->handles[h].fp = 0;
        return E_OK;
    }

    case 0x3F: { /* Fread */
        int h = (int16_t)argw(m, &a);
        uint32_t len = argl(m, &a);
        uint32_t p = argl(m, &a);
        uint8_t *tmp;
        size_t got;
        FILE *fp;

        if (IS_STD_HANDLE(h))
            fp = (h == -1 || h == -2) ? stdin : std_stream(h);  /* read from CON:/AUX: -> stdin */
        else if (handle_ok(m, h))
            fp = m->handles[h].fp;
        else
            return EIHNDL;

        if (len == 0)
            return 0;
        if (p + len > m->ramsize)
            return ERANGE_;
        tmp = malloc(len);
        got = fread(tmp, 1, len, fp);
        memcpy(m->ram + p, tmp, got);
        free(tmp);
        return (int32_t)got;
    }

    case 0x40: { /* Fwrite */
        int h = (int16_t)argw(m, &a);
        uint32_t len = argl(m, &a);
        uint32_t p = argl(m, &a);
        size_t put;
        FILE *fp;

        if (IS_STD_HANDLE(h))
            fp = std_stream(h);
        else if (handle_ok(m, h))
            fp = m->handles[h].fp;
        else
            return EIHNDL;

        if (len == 0)
            return 0;
        if (p + len > m->ramsize)
            return ERANGE_;
        if (is_console(fp)) {
            uint32_t i;
            for (i = 0; i < len; i++)
                con_putc(m, fp, m->ram[p + i]);
            fflush(fp);
            put = len; /* filtered bytes still count as written */
        } else {
            put = fwrite(m->ram + p, 1, len, fp);
        }
        return (int32_t)put;
    }

    case 0x41: { /* Fdelete */
        uint32_t p = argl(m, &a);
        int rc;
        mem_cstr(m, p, buf, sizeof buf);
        rc = fs_resolve(m, buf, host, sizeof host, 0);
        if (rc != E_OK)
            return rc;
        return remove(host) == 0 ? E_OK : EACCDN;
    }

    case 0x42: { /* Fseek */
        int32_t off = (int32_t)argl(m, &a);
        int h = (int16_t)argw(m, &a);
        int whence = (int16_t)argw(m, &a);
        FILE *fp;
        int w;

        if (IS_STD_HANDLE(h))
            return 0;                       /* char devices are not seekable */
        if (!handle_ok(m, h))
            return EIHNDL;
        fp = m->handles[h].fp;
        w = whence == 0 ? SEEK_SET : whence == 1 ? SEEK_CUR : SEEK_END;
        if (fseek(fp, off, w) != 0)
            return ERANGE_;
        return (int32_t)ftell(fp);
    }

    case 0x48: { /* Malloc */
        int32_t sz = (int32_t)argl(m, &a);
        if (sz == -1)
            return (int32_t)heap_largest(m);
        return (int32_t)heap_alloc(m, (uint32_t)sz);
    }

    case 0x49: /* Mfree */
        return heap_free(m, argl(m, &a));

    case 0x4A: { /* Mshrink */
        (void)argw(m, &a); /* reserved zero word */
        {
            uint32_t blk = argl(m, &a);
            uint32_t nsz = argl(m, &a);
            return heap_shrink(m, blk, nsz);
        }
    }

    case 0x4B: { /* Pexec */
        uint16_t mode = argw(m, &a);
        uint32_t name = argl(m, &a);
        uint32_t cmd = argl(m, &a);
        uint32_t env = argl(m, &a);
        if (mode != 0)
            m68k_fatal(&m->cpu, "Pexec mode %u is not supported", mode);
        return os_pexec(m, name, cmd, env);
    }

    case 0x00: /* Pterm0 */
        m->cur->exit_code = 0;
        longjmp(m->cur->jb, 1);

    case 0x4C: { /* Pterm */
        int code = (int16_t)argw(m, &a);
        m->cur->exit_code = code;
        longjmp(m->cur->jb, 1);
    }

    case 0x4E: { /* Fsfirst */
        uint32_t p = argl(m, &a);
        int attr = (int16_t)argw(m, &a);
        mem_cstr(m, p, buf, sizeof buf);
        return fs_fsfirst(m, buf, attr);
    }

    case 0x4F: /* Fsnext */
        return fs_fsnext(m);

    case 0x56: { /* Frename */
        char host2[PATHMAX];
        uint32_t oldp, newp;
        int rc;
        (void)argw(m, &a); /* reserved */
        oldp = argl(m, &a);
        newp = argl(m, &a);
        mem_cstr(m, oldp, buf, sizeof buf);
        rc = fs_resolve(m, buf, host, sizeof host, 0);
        if (rc != E_OK)
            return rc;
        mem_cstr(m, newp, buf, sizeof buf);
        if (fs_resolve(m, buf, host2, sizeof host2, 1) != E_OK)
            return EPTHNF;
        return rename(host, host2) == 0 ? E_OK : EACCDN;
    }

    case 0x57: { /* Fdatime */
        uint32_t p = argl(m, &a);
        int h = (int16_t)argw(m, &a);
        int wflag = (int16_t)argw(m, &a);
        uint16_t tw, dw;
        if (!handle_ok(m, h))
            return EIHNDL;
        if (wflag) /* setting timestamps is not needed by the toolchain */
            return E_OK;
        fs_stat_times(m->handles[h].path, &tw, &dw);
        m68k_wr16(&m->cpu, p, tw);
        m68k_wr16(&m->cpu, p + 2, dw);
        return E_OK;
    }

    default:
        m68k_fatal(&m->cpu, "unimplemented GEMDOS call 0x%02x", fn);
    }
    return EINVFN;
}

/* ---- BIOS --------------------------------------------------------- */

static int32_t bios_call(Machine *m, uint16_t fn, uint32_t a)
{
    switch (fn) {
    case 0x01: { /* Bconstat */
        (void)argw(m, &a);
        return 0; /* no character waiting */
    }
    case 0x02: { /* Bconin */
        (void)argw(m, &a);
        return con_in(m);
    }
    case 0x03: { /* Bconout */
        (void)argw(m, &a); /* device; always 2 in these tools */
        con_out(m, (int)(argw(m, &a) & 0xFF));
        return 1;
    }
    case 0x05: { /* Setexc: swap an exception vector.  stemu never raises
                  * exceptions, so storing the vector in low RAM is enough
                  * for the install/restore pairs the HSC tools do. */
        uint16_t num = argw(m, &a);
        uint32_t vec = argl(m, &a);
        uint32_t old = m68k_rd32(&m->cpu, (uint32_t)num * 4);
        if (vec != 0xFFFFFFFFu)
            m68k_wr32(&m->cpu, (uint32_t)num * 4, vec);
        return (int32_t)old;
    }
    default:
        m68k_fatal(&m->cpu, "unimplemented BIOS call 0x%02x", fn);
    }
    return EINVFN;
}

/* ---- XBIOS -------------------------------------------------------- */

static int32_t xbios_call(Machine *m, uint16_t fn, uint32_t a)
{
    (void)a;
    switch (fn) {
    case 0x17: { /* Gettime: high word = date, low word = time */
        uint16_t tw, dw;
        fs_now(&tw, &dw);
        return (int32_t)(((uint32_t)dw << 16) | tw);
    }
    case 0x26: { /* Supexec: run the pointed-to routine (HSC's hcc uses this).
                  * stemu has no user/supervisor distinction, so just call it:
                  * push the post-trap PC as the return address and jump.  The
                  * routine's rts resumes the dispatcher; its D0 becomes the
                  * call's result (the handler's own D0 write happens before
                  * the routine runs and is overwritten by it). */
        uint32_t routine = argl(m, &a);
        m->cpu.a[7] -= 4;
        m68k_wr32(&m->cpu, m->cpu.a[7], m->cpu.pc);
        m->cpu.pc = routine;
        return 0;
    }
    default:
        m68k_fatal(&m->cpu, "unimplemented XBIOS call 0x%02x", fn);
    }
    return EINVFN;
}

/* ---- dispatch ----------------------------------------------------- */

static const char *gemdos_name(uint16_t fn)
{
    switch (fn) {
    case 0x00: return "Pterm0";
    case 0x09: return "Cconws";
    case 0x0E: return "Dsetdrv";
    case 0x19: return "Dgetdrv";
    case 0x1A: return "Fsetdta";
    case 0x2F: return "Fgetdta";
    case 0x3B: return "Dsetpath";
    case 0x3C: return "Fcreate";
    case 0x3D: return "Fopen";
    case 0x3E: return "Fclose";
    case 0x3F: return "Fread";
    case 0x40: return "Fwrite";
    case 0x41: return "Fdelete";
    case 0x42: return "Fseek";
    case 0x47: return "Dgetpath";
    case 0x48: return "Malloc";
    case 0x49: return "Mfree";
    case 0x4A: return "Mshrink";
    case 0x4B: return "Pexec";
    case 0x4C: return "Pterm";
    case 0x4E: return "Fsfirst";
    case 0x4F: return "Fsnext";
    case 0x56: return "Frename";
    case 0x57: return "Fdatime";
    default: return "?";
    }
}

/* For traced calls, show the leading string argument where there is one. */
static void trace_call(Machine *m, int vec, uint16_t fn, uint32_t args, int32_t r)
{
    char buf[128];
    const char *extra = "";

    buf[0] = 0;
    if (vec == 1) {
        switch (fn) {
        case 0x3B: case 0x3C: case 0x3D: case 0x41: case 0x4E: case 0x4B:
            mem_cstr(m, m68k_rd32(&m->cpu, args + (fn == 0x4B ? 2 : 0)), buf, sizeof buf);
            extra = buf;
            break;
        default:
            break;
        }
        fprintf(stderr, "[gemdos] %-9s(0x%02x) %-24s -> %d (0x%x)\n",
                gemdos_name(fn), fn, extra, r, (uint32_t)r);
    } else if (vec == 13) {
        fprintf(stderr, "[bios]   fn 0x%02x -> %d\n", fn, r);
    } else {
        fprintf(stderr, "[xbios]  fn 0x%02x -> %d\n", fn, r);
    }
}

static void trap_handler(M68K *cpu, int vec)
{
    Machine *m = (Machine *)cpu->user;
    uint32_t sp = cpu->a[7];
    uint16_t fn = (uint16_t)m68k_rd16(cpu, sp);
    uint32_t args = sp + 2;
    int32_t r;

    switch (vec) {
    case 1:  r = gemdos_call(m, fn, args); break;
    case 13: r = bios_call(m, fn, args); break;
    case 14: r = xbios_call(m, fn, args); break;
    case 2: {
        /* CP/M-68K BDOS: fn in D0.W, parameter in D1.L.  The Alcyon/DR
         * toolchain binaries (CP68, C068, C168, AS68, ...) do their file I/O
         * through GEMDOS but terminate and print via this older entry. */
        uint16_t bfn = (uint16_t)cpu->d[0];
        uint32_t parm = cpu->d[1];
        switch (bfn) {
        case 0: /* System Reset = terminate */
            m->cur->exit_code = 0;
            longjmp(m->cur->jb, 1);
        case 2: /* console output */
            con_putc(m, stdout, (int)(parm & 0xff));
            r = 0;
            break;
        case 9: { /* print '$'-terminated string */
            uint32_t p = parm;
            while (p < m->ramsize && m->ram[p] != '$')
                con_putc(m, stdout, m->ram[p++]);
            r = 0;
            break;
        }
        default:
            m68k_fatal(cpu, "unexpected BDOS TRAP #2 (fn 0x%04x)", bfn);
            return;
        }
        break;
    }
    default:
        m68k_fatal(cpu, "unexpected TRAP #%d (fn 0x%04x)", vec, fn);
        return;
    }
    if (m->trace && !(vec == 13 && fn == 3))
        trace_call(m, vec, fn, args, r);
    cpu->d[0] = (uint32_t)r;
}

void os_install(Machine *m)
{
    m->cpu.trap = trap_handler;
    m->cpu.user = m;
}

/* ---- Pexec -------------------------------------------------------- */

int32_t os_pexec(Machine *m, uint32_t nameptr, uint32_t cmdptr, uint32_t envptr)
{
    char name[PATHMAX], host[PATHMAX], cmd[160];
    M68K saved = m->cpu;
    Proc *parent = m->cur;
    Proc child;
    uint32_t tpa, tpasz, bp;
    uint32_t saved_dta = m->dta;
    int rc, code;

    mem_cstr(m, nameptr, name, sizeof name);

    /* The child command line is a Pascal string, same layout as the basepage. */
    {
        uint32_t n = m68k_rd8(&m->cpu, cmdptr);
        uint32_t i;
        if (n > sizeof cmd - 1)
            n = sizeof cmd - 1;
        for (i = 0; i < n; i++)
            cmd[i] = (char)m68k_rd8(&m->cpu, cmdptr + 1 + i);
        cmd[n] = 0;
    }

    rc = fs_resolve(m, name, host, sizeof host, 0);
    if (rc != E_OK)
        return rc;

    memset(&child, 0, sizeof child);
    child.parent = parent;

    /* Allocate the TPA with the child already current, so the block (and
     * everything the child Mallocs later) is owned by it and reclaimed on
     * Pterm the way real TOS reclaims a process's memory. */
    m->cur = &child;
    tpa = heap_alloc_largest(m, &tpasz);
    if (!tpa) {
        m->cur = parent;
        return ENSMEM;
    }
    child.tpa_start = tpa;
    child.tpa_size = tpasz;

    if (m->verbose)
        fprintf(stderr, "[stemu] Pexec %s \"%s\" (tpa %06x+%x)\n", host, cmd, tpa, tpasz);

    rc = prg_load(m, host, tpa, tpasz, cmd, envptr, &bp);
    if (rc != E_OK) {
        heap_free_owner(m, &child);
        m->cur = parent;
        m->cpu = saved;
        return rc;
    }
    child.basepage = bp;

    if (setjmp(child.jb) == 0) {
        uint32_t sp = (tpa + tpasz - 16) & ~1u;
        int i;
        for (i = 0; i < 8; i++) {
            m->cpu.d[i] = 0;
            m->cpu.a[i] = 0;
        }
        /* TOS entry convention: 0(sp) = return address, 4(sp) = basepage. */
        m68k_wr32(&m->cpu, sp, 0);
        m68k_wr32(&m->cpu, sp + 4, bp);
        m->cpu.a[7] = sp;
        m->cpu.pc = bp + 0x100;
        m->cpu.halted = 0;
        m68k_run(&m->cpu);
        code = 0;
    } else {
        code = child.exit_code;
    }

    /* Close the child's still-open files and reclaim its memory, as Pterm does
     * on real TOS.  Without this a long MAKE run exhausts handles and memory. */
    {
        int i;
        for (i = FIRST_FILE_HANDLE; i < MAX_HANDLES; i++) {
            if (m->handles[i].used && m->handles[i].owner == &child) {
                fclose(m->handles[i].fp);
                m->handles[i].used = 0;
                m->handles[i].fp = 0;
                m->handles[i].owner = 0;
            }
        }
    }
    heap_free_owner(m, &child);

    m->cur = parent;
    m->cpu = saved;
    m->dta = saved_dta;
    return code;
}
