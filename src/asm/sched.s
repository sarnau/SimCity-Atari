| sched.s - The cooperative context switch: task_yield / task_resume (hand-written 68000 assembly).
|
| These two are the ONLY genuinely-asm part of the green-thread kernel - the rest of scheduler.c
| (task_park, task_activate, task_create, task_sched_timer, task_scheduler, ...) is ordinary C.
| A context switch swaps the CPU stack pointer between two coroutines, which has no portable C
| spelling, so the reconstruction leaves task_yield/task_resume to this file.  Each one:
|   1. saves the caller's callee-saved registers on the CURRENT stack (d3-d7/a3-a5),
|   2. calls its C helper (task_park / task_activate) to update the task tables,
|   3. writes the live SP into the caller task's TASK.saved_sp (+0x0c) - the resume point,
|   4. loads the OTHER context's saved_sp into SP, pops ITS registers, and rts's into it.
| Note the asymmetry: 8 registers are pushed (d3-d7/a3-a5) but 9 are popped (d3-d7/a3-a6).  The
| extra a6 balances the LINK frame and matches the 0x24-byte initial frame task_create plants
| below a new task's entry (9 longs: garbage regs + the entry address that the final rts jumps to).
|
|   task_yield(ticks)  0x39e7c - park self via task_park, switch to the scheduler task, return to it.
|   task_resume(slot)  0x39ea6 - activate slot's task via task_activate, switch INTO it (d0 = retval).
|
| task_tcb_array[0] (0x82428) is the scheduler TCB; its saved_sp holds the scheduler's resume point.
| VERIFIED byte-exact by recon/verify_asm.py.

	.text

| ---- task_yield_l @ 0x39e7c (44 bytes) ----
| Exported as task_yield_l (takes a LONG ticks); the C `task_yield(ticks)` macro in simcity.h casts
| the arg to long and calls this.  (K&R hcc won't coerce int->long at a call, and its cpp mis-handles
| a self-referential macro, so the cast is funnelled through this distinctly-named entry.)
	.globl	task_yield_l
task_yield_l:
	link.w	%a6,#0
	movem.l	%d3-%d7/%a3-%a5,-(%sp)	| save this task's callee regs on its own stack
	move.l	(0x8,%a6),-(%sp)	| push ticks
	jsr	task_park		| self = task_park(ticks) -> d0
	addq.l	#4,%sp
	movea.l	%d0,%a0			| a0 = self (the just-parked task)
	move.l	%sp,(0xc,%a0)		| self->saved_sp = sp  (capture our resume point)
	movea.l	#task_tcb_array,%a0	| a0 = &task_tcb_array[0] (scheduler TCB)
	movea.l	(0xc,%a0),%sp		| sp = scheduler->saved_sp  (switch to scheduler stack)
	movem.l	(%sp)+,%d3-%d7/%a3-%a6	| restore scheduler regs (a6 = its LINK frame)
	rts				| return into the scheduler (after its task_resume)

| ---- task_resume @ 0x39ea6 (46 bytes) ----
	.globl	task_resume
task_resume:
	link.w	%a6,#0
	movem.l	%d3-%d7/%a3-%a5,-(%sp)	| save the scheduler's callee regs on the scheduler stack
	move.w	(0x8,%a6),-(%sp)	| push slot (word)
	jsr	task_activate		| task = task_activate(slot) -> d0
	addq.l	#2,%sp
	movea.l	#task_tcb_array,%a1	| a1 = &task_tcb_array[0] (scheduler TCB)
	move.l	%sp,(0xc,%a1)		| scheduler->saved_sp = sp  (capture the scheduler resume point)
	movea.l	%d0,%a0			| a0 = task
	movea.l	(0xc,%a0),%sp		| sp = task->saved_sp  (switch INTO the task)
	move.w	(0x2,%a0),%d0		| d0 = task->retval
	movem.l	(%sp)+,%d3-%d7/%a3-%a6	| restore the task's regs (first resume: garbage + entry via rts)
	rts				| jump into the task
