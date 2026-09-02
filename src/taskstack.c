/*
 * taskstack.c - the one helper that hands out a fresh task stack pointer.
 *
 * Its own translation unit: task_init reaches it with jsr, not bsr, so in the
 * original it is not part of the scheduler's object file, and the linker put
 * it between task_resume and init_rci_demand - exactly where a one-function
 * module sitting between those two would land.
 */
#include "../include/simcity.h"
void *task_get_stack_ptr()
{
    char frame[128];
    return frame;
}
