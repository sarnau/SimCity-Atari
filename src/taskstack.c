/*
 * taskstack.c - the one helper that hands out a fresh task stack pointer.
 *
 * Its own translation unit: task_init reaches it with jsr, not bsr, so in the
 * original it is not part of the scheduler's object file, and the linker put
 * it between task_resume and init_rci_demand - exactly where a one-function
 * module sitting between those two would land.
 */
#include "../include/simcity.h"
/*
 * The top of the region the task stacks are carved out of: 128 bytes below
 * the current frame.
 *
 * The zero-length array is how the original gets at the frame pointer itself -
 * hcc gives a zero-size local offset 0, so `(long)frame` is `move.l a6,d0`
 * with an empty LINK.  Declaring `char frame[128]` instead makes hcc reserve
 * the space and emit `lea -128(a6),a0`, which is not what the original does.
 */
void *task_get_stack_ptr()
{
    char frame[0];
    return (void *)((long)frame - 128);
}
