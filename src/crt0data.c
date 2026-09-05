/*
 * crt0data.c - dLibs runtime data: crt0's two panic strings and the runtime variables it and
 *   the C library keep.  DATA+0x00000, the first object in the image.
 *
 * Split out of data.c: data.c was a catch-all our re-split created, and its contents
 * are seven separate objects in the shipped binary - the gaps between the 26 objects
 * that place exactly.  See docs/BYTE-IDENTICAL-LINK.md.
 */
#include "../include/simcity.h"


/* 0x43b26: the crt0 diagnostics, the first bytes of DATA and so the first object's -
   src/asm/libc.s is the only thing that names them, and it did so by raw address. */
char msg_no_memory[20] = "Not enough memory\r\n";

char msg_stack_overflow[17] = "Stack overflow\r\n";

short  errno = 0;

short  argc = 0;

char **argv = 0;

void  *_base = 0;

void  *etext = 0;

void  *edata = 0;

void  *_end_ = 0;
