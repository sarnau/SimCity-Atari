/*
 * scheduler.c - Cooperative task scheduler  (Track B reconstruction, Phase 4)
 *
 * Hand-cleaned from the Ghidra decompile.  SimCity's tiny VBL-driven green-thread kernel:
 * TCBs live in task_tcb_array[5], a task sleeps by putting itself on the 5-slot
 * task_timer_table with a VBL countdown, and slot 0 is the scheduler task.  Stacks are carved
 * from a pool growing down from task_stack_top.  The management functions (task_scheduler /
 * task_init / task_vbl_tick / task_shutdown / task_current_task_index) are frameless C -
 * Sozobon omits the LINK frame for a void/no-arg function.
 *
 * task_yield/task_resume perform the context switch: they store the frame's stack pointer
 * into TASK.saved_sp and reload the other context's saved_sp to resume it.  That SP swap has no
 * portable C spelling, so those two live in src/asm/sched.s (byte-exact) - the only genuinely-asm
 * part of the kernel; task_park/task_activate (their C helpers) stay here.  Sozobon C: int = 16-bit.
 */
#include "../include/simcity.h"

/* Spawn a green thread: carve its stack, plant the entry point so it starts there on its
   first resume, and either block it on a wait-queue, leave it suspended, or schedule it
   after start_delay VBL ticks.  Returns the new task id. */
/* Request a city load and block until the sim task has acknowledged it. */
void request_loadcity_sim()
{
    sim_reinit_request |= SIM_LOADCITY;
    while (sim_reinit_request & SIM_LOADCITY)
        task_yield(0);
}

/* Request a new city and block until the sim task has acknowledged it. */
void reque_newci_sim()
{
    sim_reinit_request |= SIM_NEWCITY;
    while (sim_reinit_request & SIM_NEWCITY)
        task_yield(0);
}

/* Park the current task (sleep for `delay` VBLs, or suspend if delay == -1) and hand the
   CPU back to the scheduler task (slot 0).  Returns the task that was parked. */
void sim_request_pause()
{
    SIM_SPEED saved = g_sim_speed;

    g_sim_speed = SIM_SPEED_PAUSE;
    sim_reinit_request |= SIM_PAUSE;
    while (sim_reinit_request & SIM_PAUSE)
        task_yield(0);
    g_sim_speed = saved;
}

/* Sleep the caller for `ticks` VBL ticks (yield the CPU).
   task_yield performs the coroutine stack-pointer swap - park self via task_park(), stash the
   live SP in self->saved_sp, then load the scheduler's saved_sp and rts back to it.  The SP swap
   has no portable C spelling, so the real routine is hand-asm in src/asm/sched.s (byte-exact).
   void task_yield(long ticks); */

/* Put `task` on the first free timer slot with a VBL countdown. */
void sched_timer_task(task, ticks)
register TASK *task;                                 /* a3 */
long ticks;
{
    register short i;                                /* d3 - counted, never read */
    register TASK_TIMER *t;                          /* a4 */

    for (t = task_timer_table, i = 0; t->task != NULL; i++, t++)
        ;
    t->countdown = ticks;
    t->task = task;
    task->state = TASK_SLEEPING;
    task->wait_obj = (void *)t;
}

/* Resume the task in slot `slot` (called from the scheduler); returns its retval.
   task_resume is the other half of the coroutine swap - activate the slot's task via
   task_activate(), stash the scheduler's live SP in task_tcb_array[0].saved_sp, then load
   task->saved_sp and rts INTO the task (its entry, on the first resume).  Hand-asm, see
   src/asm/sched.s (byte-exact).   short task_resume(short slot); */

/* Pause the simulation and block until the pause request is acknowledged, then restore the
   previous speed.  Used to freeze the sim while a modal dialog is up. */
short task_create(stack_size, queue_mode, start_delay, entry)
short stack_size;
TASK_QUEUE_MODE queue_mode;
short start_delay;
void *entry;
{
    register TASK *task;                                     /* a3 */
    register TASK_QUEUE *q;                                  /* a4 - never assigned here:
                                                                the wait-queue arrives in A4 */
    long newtop;

    task = task_next_ptr;
    task->saved_sp = (void *)task_stack_top;                 /* top of this task's stack */
    stack_size &= 0xfffe;                                    /* in place, on the parameter */
    newtop = task_stack_top - (stack_size + 0x24);           /* reserve stack + 0x24 frame */
    task_stack_top = newtop;
    ((TASK_FRAME *)task->saved_sp)->entry = entry;           /* first resume jumps to entry */

    if (queue_mode) {                                        /* block on a wait-queue */
        q->tasks[q->count++] = task;
        task->wait_obj = (void *)q;
        task->reserved = 0;
        task->state = TASK_BLOCKED;
    } else if (start_delay != -1) {                          /* wake after start_delay ticks */
        sched_timer_task(task, (long)start_delay);           /* K&R: cast to the long param */
    } else {                                                 /* created but not scheduled */
        task->state = TASK_SUSPENDED;
    }

    task->retval = 0;
    task_next_ptr++;
    return task_count++;
}

/* Approximate the current stack pointer as the address of a local frame buffer - used to
   snapshot a task's SP for the cooperative context switch. */
/* Index of the task that is currently RUNNING. */
short task_current_task_index()
{
    register short i;                                /* d3 */
    register TASK *task;                             /* a3 */

    task = task_tcb_array;
    i = 0;
    while (task->state != TASK_RUNNING) {
        task++;
        i++;
    }
    return i;
}

/* Install or remove the game's VBL handler, saving/restoring the screen state around it.
   do_save_state != 0: snapshot the palette + key-repeat rate, slow the repeat, disable the
   key click, and add `old_handler` to the system VBL queue.  do_save_state == 0: restore all
   of that and swap `old_handler` out of the queue for `new_handler`.  Runs supervisor-mode. */
TASK *task_park(delay)
long delay;                              /* stays in the frame */
{
    register TASK_TIMER *tt = task_timer_table;   /* a3 */
    register TASK *self = g_current_task;         /* a4 */
    register int i;                               /* d3 */
    TASK *ret;                                    /* frame -4 */

    if (delay == -1) {
        self->state = TASK_SUSPENDED;
    } else {
        self->state = TASK_SLEEPING;
        for (i = 0; i < 5; i++, tt++)     /* first free timer slot */
            if (tt->task == NULL)
                break;
        tt->task = self;
        tt->countdown = delay;
        self->wait_obj = (void *)tt;
    }
    self->retval = 0;
    task_tcb_array[0].state = TASK_RUNNING;                  /* the scheduler runs next */
    ret = self;                                              /* staged in the frame */
    g_current_task = task_tcb_array;
    return ret;
}

/* ------------------------------------------------------------- scheduler management (C) */

/* Make the task in timer slot `slot` current and free the slot; the scheduler sleeps. */
TASK *task_activate(slot)
short slot;
{
    register TASK_TIMER *t;                          /* a3 */
    register TASK *task;                             /* a4 */

    t = &task_timer_table[slot];
    task = t->task;
    g_current_task = task;
    t->task = NULL;
    task->state = TASK_RUNNING;
    task_tcb_array[0].state = TASK_SLEEPING;
    return task;
}

/* VBL tick handler (installed as the VBL callback): age the five task timers, bump the global
   tick counter, and pump the sound driver one frame. */
void task_vbl_tick()
{
    register short slot;                             /* d3 */
    register TASK_TIMER *t;                          /* a3 */

    for (t = task_timer_table, slot = 0; slot < 5; slot++, t++)
        t->countdown--;
    g_vbl_ticks++;
    sound_vbl();
}

/* SCHEDULE's own .bss, 0x72ee0..0x72f0a - see the note at the head of data_bss.c.  The five
   are one run in the shipped binary and hcc emits them in declaration order, so g_task_quit
   and g_old_vbl_task cannot be file-scope globals in data_bss.c (those become commons, which
   LD puts after every .bss section) and the other three cannot stay statics inside
   vbl_install_task (that would put them ahead of g_task_quit). */
static BOOL g_task_quit;	/* 0x00072ee0 */
static byte g_task_old_conterm;	/* 0x00072ee2 */
static short g_old_kbrate;	/* 0x00072ee4 */
static void * g_old_vbl_task;	/* 0x00072ee6 */
static short g_old_palette[16];	/* 0x00072eea */

/* The scheduler loop: until asked to quit, resume any task whose timer has expired.  On exit,
   remove the VBL handler and restore the saved screen state. */
void *vbl_install_task(old_handler, new_handler, do_save_state)
void *old_handler;
void *new_handler;
short do_save_state;
{

    ushort n;
    void  *ret;
    long   ssp;
    register short i;
    register ulong *q;

    sound_stop();
    if (do_save_state != 0) {
        g_old_kbrate = Kbrate(-1, -1);                                 /* snapshot key repeat */
        Kbrate(0x10, 6);                                               /* slow it right down */
        for (i = 0; i < 16; i++)                                       /* snapshot the palette */
            g_old_palette[i] = Setcolor(i, -1);
    } else {
        Kbrate((uint)g_old_kbrate >> 8, g_old_kbrate & 0xff);          /* restore key repeat */
        Setpallete(g_old_palette);
    }

    ssp = Super(0L);                                  /* enter supervisor mode */
    if (vid_sync_mode & 2)                            /* Shifter sync: 50Hz PAL vs 60Hz NTSC */
        g_is_pal = 1;
    else
        g_is_pal = 0;
    q = (ulong *)_vblqueue;
    n = nvbls;

    if (do_save_state != 0) {                         /* --- install --- */
        g_task_old_conterm = conterm;
        conterm = g_task_old_conterm & ~1;           /* silence the key click */
        for (i = 0; i < n; i++, q++)
            if (*q == 0) {                           /* first free slot */
                *q = (ulong)old_handler;
                Super(ssp);                          /* back to user mode */
                return NULL;
            }
        ret = (void *)*--q;                           /* queue full: reuse the last slot */
        *q = (ulong)old_handler;
        Super(ssp);                                   /* back to user mode */
        return ret;
    }

    conterm = g_task_old_conterm;                     /* --- uninstall --- */
    for (i = 0; i < n; i++, q++)
        if (*q == (ulong)old_handler) {                /* found our slot: put new_handler back */
            *q = (ulong)new_handler;
            Super(ssp);                               /* back to user mode */
            return NULL;
        }
    return;                        /* no value: the original falls out with d0 as it lies */
}

/* Bring the cooperative scheduler up: install the VBL tick handler (saving the old one),
   capture the stack extent, seed the tick counter, reset the task table, and spawn the
   scheduler task itself. */
void task_scheduler()
{
    register short slot;                             /* d3 */
    register TASK_TIMER *t;                          /* a3 - walked, not indexed */
    register TASK *unused;                           /* a4 - saved, never used */

    while (g_task_quit == NO) {
        for (t = task_timer_table, slot = 0; slot < 5; t++, slot++)
            if (t->task != NULL && t->countdown <= 0)
                task_resume(slot);
    }
    vbl_install_task(task_vbl_tick, g_old_vbl_task, 0);
}

void task_init()
{

    g_old_vbl_task = vbl_install_task(task_vbl_tick, (void *)0, 1);
    task_stack_top = (long)task_get_stack_ptr();
    task_stack_limit = _break;                        /* heap break = bottom of task stacks */
    g_vbl_ticks = Random();
    g_task_quit = NO;
    task_next_ptr = task_tcb_array;
    task_count = 0;
    memset((char *)task_timer_table, 0, 40);          /* 5 x TASK_TIMER */
    task_create(0x100, TASK_SCHEDULED, 0, task_scheduler);
}

/* Ask the scheduler to stop after the current pass. */
void task_shutdown()
{
    g_task_quit = YES;
}

