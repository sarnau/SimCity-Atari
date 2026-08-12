/* prg.c - GEMDOS 0x601A program loader (header, basepage, relocation). */

#include "stemu.h"

#include <stdlib.h>
#include <string.h>

static uint32_t be16(const uint8_t *p) { return ((uint32_t)p[0] << 8) | p[1]; }

static uint32_t be32(const uint8_t *p)
{
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3];
}

int prg_load(Machine *m, const char *hostpath, uint32_t tpa_start, uint32_t tpa_size,
             const char *cmdline, uint32_t envaddr, uint32_t *basepage_out)
{
    FILE *f = fopen(hostpath, "rb");
    uint8_t *img;
    long fsize;
    uint32_t tsz, dsz, bsz, ssz, tbase, dbase, bbase, bp, need;
    size_t got;
    int rc = E_OK;

    if (!f)
        return EFILNF;
    if (fseek(f, 0, SEEK_END) != 0) {
        fclose(f);
        return EPLFMT;
    }
    fsize = ftell(f);
    rewind(f);
    if (fsize < 28) {
        fclose(f);
        return EPLFMT;
    }
    img = malloc((size_t)fsize);
    got = fread(img, 1, (size_t)fsize, f);
    fclose(f);
    if (got != (size_t)fsize) {
        free(img);
        return EPLFMT;
    }

    if (be16(img) != 0x601A) {
        free(img);
        return EPLFMT;
    }
    tsz = be32(img + 2);
    dsz = be32(img + 6);
    bsz = be32(img + 10);
    ssz = be32(img + 14);

    if (28 + tsz + dsz + ssz > (uint32_t)fsize) {
        free(img);
        return EPLFMT;
    }

    bp = tpa_start;
    tbase = bp + 0x100;
    dbase = tbase + tsz;
    bbase = dbase + dsz;
    need = 0x100 + tsz + dsz + bsz;
    if (need > tpa_size) {
        free(img);
        return ENSMEM;
    }

    memset(m->ram + bp, 0, 0x100);
    memcpy(m->ram + tbase, img + 28, tsz);
    memcpy(m->ram + dbase, img + 28 + tsz, dsz);
    memset(m->ram + bbase, 0, bsz);

    /* Relocation: offsets are relative to the text base; delta is the text base
     * itself because the file is linked for address 0. */
    {
        const uint8_t *rel = img + 28 + tsz + dsz + ssz;
        uint32_t rleft = (uint32_t)fsize - (28 + tsz + dsz + ssz);
        uint32_t limit = tsz + dsz;
        uint32_t off;

        if (rleft >= 4) {
            off = be32(rel);
            rel += 4;
            rleft -= 4;

            while (off != 0) {
                if (off + 4 > limit) {
                    rc = EPLFMT;
                    break;
                }
                m68k_wr32(&m->cpu, tbase + off, m68k_rd32(&m->cpu, tbase + off) + tbase);

                for (;;) {
                    uint8_t b;
                    if (rleft == 0) {
                        off = 0; /* truncated list; treat as end */
                        break;
                    }
                    b = *rel++;
                    rleft--;
                    if (b == 0) {
                        off = 0;
                        break;
                    }
                    if (b == 1) {
                        off += 254; /* skip 254 bytes, no fixup */
                        continue;
                    }
                    off += b;
                    break;
                }
            }
        }
    }
    free(img);
    if (rc != E_OK)
        return rc;

    /* Basepage */
    m68k_wr32(&m->cpu, bp + 0x00, tpa_start);
    m68k_wr32(&m->cpu, bp + 0x04, tpa_start + tpa_size);
    m68k_wr32(&m->cpu, bp + 0x08, tbase);
    m68k_wr32(&m->cpu, bp + 0x0C, tsz);
    m68k_wr32(&m->cpu, bp + 0x10, dbase);
    m68k_wr32(&m->cpu, bp + 0x14, dsz);
    m68k_wr32(&m->cpu, bp + 0x18, bbase);
    m68k_wr32(&m->cpu, bp + 0x1C, bsz);
    m68k_wr32(&m->cpu, bp + 0x20, 0);
    m68k_wr32(&m->cpu, bp + 0x24, m->cur ? m->cur->basepage : 0);
    m68k_wr32(&m->cpu, bp + 0x28, 0);
    m68k_wr32(&m->cpu, bp + 0x2C, envaddr);

    /* Command line: Pascal-style, length byte then text, at basepage+0x80. */
    {
        size_t n = cmdline ? strlen(cmdline) : 0;
        size_t i;
        if (n > 125)
            n = 125;
        m68k_wr8(&m->cpu, bp + 0x80, (uint32_t)n);
        for (i = 0; i < n; i++)
            m68k_wr8(&m->cpu, bp + 0x81 + (uint32_t)i, (uint8_t)cmdline[i]);
        m68k_wr8(&m->cpu, bp + 0x81 + (uint32_t)n, 0);
    }

    m->cpu.text_base = tbase;
    m->cpu.text_end = tbase + tsz;
    *basepage_out = bp;
    return E_OK;
}
