/* heap.c - GEMDOS Malloc/Mfree/Mshrink over the TPA.
 *
 * A simple address-ordered block list with coalescing.  This mirrors TOS
 * closely enough that the dLibs startup sequence (Mshrink the program down to
 * its real size, then Malloc the rest as the C heap) behaves as it does on
 * real hardware.
 */

#include "stemu.h"

#include <stdlib.h>

#define ALIGN(x) (((x) + 1u) & ~1u)

void heap_init(Machine *m, uint32_t start, uint32_t end)
{
    Block *b = calloc(1, sizeof *b);

    b->start = start;
    b->size = end - start;
    b->free = 1;
    b->next = 0;
    m->blocks = b;
    m->tpa_start = start;
    m->tpa_end = end;
}

static void coalesce(Machine *m)
{
    Block *b = m->blocks;

    while (b && b->next) {
        if (b->free && b->next->free) {
            Block *n = b->next;
            b->size += n->size;
            b->next = n->next;
            free(n);
            continue;
        }
        b = b->next;
    }
}

/* Split `b` so that it is exactly `size` bytes, returning the remainder to the
 * free list.  No split happens if the remainder would be too small to use. */
static void split(Block *b, uint32_t size)
{
    if (b->size <= size + 15)
        return;
    {
        Block *n = calloc(1, sizeof *n);
        n->start = b->start + size;
        n->size = b->size - size;
        n->free = 1;
        n->next = b->next;
        b->next = n;
        b->size = size;
    }
}

uint32_t heap_alloc(Machine *m, uint32_t size)
{
    Block *b;

    size = ALIGN(size ? size : 2);
    for (b = m->blocks; b; b = b->next) {
        if (b->free && b->size >= size) {
            split(b, size);
            b->free = 0;
            b->owner = m->cur;
            return b->start;
        }
    }
    return 0;
}

uint32_t heap_largest(Machine *m)
{
    Block *b;
    uint32_t best = 0;

    for (b = m->blocks; b; b = b->next)
        if (b->free && b->size > best)
            best = b->size;
    return best;
}

uint32_t heap_alloc_largest(Machine *m, uint32_t *size_out)
{
    Block *b, *best = 0;

    for (b = m->blocks; b; b = b->next)
        if (b->free && (!best || b->size > best->size))
            best = b;
    if (!best)
        return 0;
    best->free = 0;
    best->owner = m->cur;
    if (size_out)
        *size_out = best->size;
    return best->start;
}

/* Reclaim every block owned by `owner`.  Real TOS does this on Pterm; without
 * it a long MAKE run would leak each child's Malloc'd memory. */
void heap_free_owner(Machine *m, void *owner)
{
    Block *b;

    for (b = m->blocks; b; b = b->next)
        if (!b->free && b->owner == owner)
            b->free = 1;
    coalesce(m);
}

int heap_free(Machine *m, uint32_t addr)
{
    Block *b;

    for (b = m->blocks; b; b = b->next) {
        if (b->start == addr && !b->free) {
            b->free = 1;
            coalesce(m);
            return E_OK;
        }
    }
    return EIHNDL;
}

int heap_shrink(Machine *m, uint32_t addr, uint32_t newsize)
{
    Block *b;

    newsize = ALIGN(newsize ? newsize : 2);
    for (b = m->blocks; b; b = b->next) {
        if (b->start != addr || b->free)
            continue;
        if (newsize > b->size)
            return ENSMEM;
        split(b, newsize);
        coalesce(m);
        return E_OK;
    }
    return EIHNDL;
}
