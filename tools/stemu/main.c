/* main.c - stemu: run Sozobon Atari ST toolchain programs without a TOS ROM. */

#include "stemu.h"

#include <ctype.h>
#include <stdlib.h>
#include <string.h>

static void usage(void)
{
    fputs(
        "usage: stemu [-d [X:]DIR] [-m MB] [-p PATH] [-v] [-t] [-E] PROGRAM [args...]\n"
        "\n"
        "  -d [X:]DIR  map a host directory to a GEMDOS drive (default drive C)\n"
        "  -m MB       emulated RAM in megabytes (default 8)\n"
        "  -p PATH     initial GEMDOS working directory (default \\)\n"
        "  -v          trace Pexec and program loads on stderr\n"
        "  -t          trace every GEMDOS/BIOS/XBIOS call on stderr\n"
        "  -E          emit raw console bytes (do not filter VT52 escapes)\n"
        "\n"
        "PROGRAM is a GEMDOS path (C:\\MAKE.TTP) or a host path.\n",
        stderr);
    exit(2);
}

int main(int argc, char **argv)
{
    Machine mm;
    Machine *m = &mm;
    uint32_t ramsize = 8u * 1024 * 1024;
    const char *initpath = "\\";
    char cmdline[160];
    char host[PATHMAX];
    uint32_t envaddr, tpa, tpasz, bp;
    Proc root;
    int i, rc, argi;

    memset(m, 0, sizeof *m);
    m->cur_drive = 2; /* C: */
    for (i = 0; i < MAX_DRIVES; i++)
        strcpy(m->cur_path[i], "\\");

    for (argi = 1; argi < argc && argv[argi][0] == '-'; argi++) {
        const char *o = argv[argi];
        if (strcmp(o, "-d") == 0 && argi + 1 < argc) {
            const char *spec = argv[++argi];
            int drive = 2;
            if (spec[0] && spec[1] == ':') {
                drive = toupper((unsigned char)spec[0]) - 'A';
                spec += 2;
                if (drive < 0 || drive >= MAX_DRIVES)
                    usage();
            }
            free(m->drive_root[drive]);
            m->drive_root[drive] = strdup(spec);
        } else if (strcmp(o, "-m") == 0 && argi + 1 < argc) {
            ramsize = (uint32_t)strtoul(argv[++argi], 0, 0) * 1024u * 1024u;
        } else if (strcmp(o, "-p") == 0 && argi + 1 < argc) {
            initpath = argv[++argi];
        } else if (strcmp(o, "-v") == 0) {
            m->verbose = 1;
        } else if (strcmp(o, "-t") == 0) {
            m->trace = 1;
        } else if (strcmp(o, "-E") == 0) {
            m->raw_console = 1;
        } else {
            usage();
        }
    }
    if (argi >= argc)
        usage();
    if (!m->drive_root[2])
        m->drive_root[2] = strdup(".");
    snprintf(m->cur_path[m->cur_drive], PATHMAX, "%s", initpath);

    if (ramsize < 1024u * 1024u || ramsize > 14u * 1024 * 1024)
        ramsize = 8u * 1024 * 1024;
    m->ram = calloc(1, ramsize);
    m->ramsize = ramsize;
    if (!m->ram) {
        fputs("stemu: out of memory\n", stderr);
        return 1;
    }

    m68k_init(&m->cpu, m->ram, m->ramsize);
    os_install(m);
    heap_init(m, 0x1000, ramsize);

    /* An empty (double-NUL terminated) environment block. */
    envaddr = heap_alloc(m, 16);
    memset(m->ram + envaddr, 0, 16);

    /* Build the child command line from the remaining arguments. */
    cmdline[0] = 0;
    for (i = argi + 1; i < argc; i++) {
        if (cmdline[0])
            strncat(cmdline, " ", sizeof cmdline - strlen(cmdline) - 1);
        strncat(cmdline, argv[i], sizeof cmdline - strlen(cmdline) - 1);
    }

    if (fs_resolve(m, argv[argi], host, sizeof host, 0) != E_OK)
        snprintf(host, sizeof host, "%s", argv[argi]); /* fall back to a host path */

    tpa = heap_alloc_largest(m, &tpasz);
    if (!tpa) {
        fputs("stemu: no memory for the TPA\n", stderr);
        return 1;
    }

    memset(&root, 0, sizeof root);
    root.tpa_start = tpa;
    root.tpa_size = tpasz;
    m->cur = &root;

    rc = prg_load(m, host, tpa, tpasz, cmdline, envaddr, &bp);
    if (rc != E_OK) {
        fprintf(stderr, "stemu: cannot load %s (GEMDOS error %d)\n", host, rc);
        return 1;
    }
    root.basepage = bp;

    if (m->verbose)
        fprintf(stderr, "[stemu] load %s \"%s\" (tpa %06x+%x, basepage %06x)\n",
                host, cmdline, tpa, tpasz, bp);

    if (setjmp(root.jb) == 0) {
        uint32_t sp = (tpa + tpasz - 16) & ~1u;
        m68k_wr32(&m->cpu, sp, 0);
        m68k_wr32(&m->cpu, sp + 4, bp);
        m->cpu.a[7] = sp;
        m->cpu.pc = bp + 0x100;
        m68k_run(&m->cpu);
        root.exit_code = 0;
    }

    fflush(stdout);
    return root.exit_code & 0xFF;
}
