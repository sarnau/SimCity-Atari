/* Copyright (c) 1989,1991 by Sozobon, Limited.  Author: Tony Andrews
 *
 * Permission is granted to anyone to use this software for any purpose
 * on any computer system, and to redistribute it freely, with the
 * following restrictions:
 * 1) No charge may be made other than reasonable charges for reproduction.
 * 2) Modified versions must be clearly marked as such.
 * 3) The authors are not responsible for any harmful consequences
 *    of using this software, even if they result from defects in it.
 */

/*
 * The code in this file deals with "registerizing" local variables and
 * parameters. The general idea is to look for highly referenced local
 * variables and parameters and effectively turn them into register
 * variables automatically. Only the D registers are used, currently, so
 * for pointer variables, a manual "register" declaration in the source
 * code is actually better.
 *
 * We need to be certain of several things about a variable before placing
 * it in a register. It's address must not be taken, and it must not be
 * referred to through "aliases" (e.g. when casting to a shorter object).
 * It must be able to fit in a register. And to keep things like printf from
 * breaking, parameters can only be registerized if none of the parameters
 * have their address taken.
 *
 * The compiler makes this all possible by placing "hints" within the
 * generated assembly code. These hints appear as comments, but are parsed
 * by the optimizer, and the information is stashed away by calling addvar().
 * The hints give us the size and offset of each parameter and local variable.
 * Their names are also given, although that information isn't needed here.
 *
 * There are tradeoffs to be wary of when registerizing. If no register
 * variables exist yet, then "movem" instructions have to be added, requiring
 * more references to make this worthwhile. In the case of parameters, the
 * register has to be initialized from the stack. The four cases are:
 *
 *	Locals	w/ other regs:	1 reference  required
 *		no other regs:	4 references required
 *	Parms	w/ other regs:	2 references required
 *		no other regs:	6 references required
 *
 * The numbers above represent the break-even point based on a savings of
 * 2 bytes per reference, and the incremental cost of adding "movem" or
 * "move" instructions as needed.
 *
 * This optimizes for space only. To optimize for time, each reference would
 * be weighted based on the loop nesting level at which it occurs.
 */

#include "top.h"
static char *masktos();
static int dorspec();
static int stomask();
static void fixref();
static void addinits();
static void addmovem();
static INST *findlnk();
static void droplink();
static void shrinkframe();
static void fixmove();
static void lrewrite();
static void do_sort();
static long sortkey();
static void sort_table();
static bool overlaps();
static bool ck_aref();
static void ck_aliases();
static void lassign();
static void ckref();
static void lcheck();
static void renumber();

#define	MAXLOCALS	100

static	struct	linfo {
	long	offset;		/* offset from A6 */
	int	size;		/* size of the object */
	int	ref;		/* # of references to the local */
	int	reg;		/* reg. we assigned it to */
	int	flags;		/* length, etc. */
} locals[MAXLOCALS];

#define	ALIASED		0x1	/* offset is aliased with another */
#define	ADDR_TAKEN	0x2	/* address of the variable was taken */
#define	REGDECL		0x4	/* declared 'register' in the source */
#define	SHFDECL		0x8	/* compound-shifted in the source (;shf) */

#define	IS_LOCAL(x)	(locals[(x)].offset < 0)
#define	IS_PARM(x)	(locals[(x)].offset > 0)

static	bool	paddr;		/* address of a parameter was taken */
static	int	lcnt;		/* number of local variables we've seen */
static	int	rcnt;		/* number of locals that got registerized */

int	omask;			/* registers HCC itself allocated (movem mask) */
int	nmask;			/* new register mask (promoted vars) */

int	shf_mask;		/* regs holding compound-shifted vars */
static int	dperm;		/* a d-register permutation is pending */
static int	dmap[16];	/* old register -> new register */
static int	dseq[16];	/* d-registers in source declaration order */
static int	dseqn;
bool	f_framed;		/* fn still has its LINK after droplink */

/*
 * addvar(size, off) - add a variable entry for the current function
 *
 * These come from hints the compiler gives us about local variables.
 * We use the size and offset here to make sure we don't have aliasing
 * problems with the local variables we want to registerize.
 */
void
addvar(size, off)
int	size;
int	off;
{
	locals[lcnt].offset = off;
	locals[lcnt].size = size;
	locals[lcnt].flags = 0;
	locals[lcnt].ref = 0;

	lcnt++;
}

/*
 * clrvar() - clear the variable list
 */
/*
 * markreg(off) - flag the local at 'off' as register-declared
 *
 * v123 reconstruction: SIMCITY.PRG promotes exactly the shorts the source
 * declared 'register' (3-reference locals promoted, 6-reference ones not),
 * so promotion follows the declaration, not the reference count.  hcc 1.40
 * gives no such hint; the staging filter derives it from the C source and
 * emits ";rgs <off>" lines that io.c routes here.
 */
void
markreg(off)
int	off;
{
	register int	i;

	for (i = 0; i < lcnt; i++)
		if (locals[i].offset == off) {
			locals[i].flags |= REGDECL;
			if (dseqn < 16)
				dseq[dseqn++] = -1;	/* a slot top will fill */
			return;
		}
}

/*
 * markshf(off) - the register local at 'off' is target of a compound
 * shift in the source (";shf <off>"); hcc shifts such a variable in
 * place, which the ;rgs staging cannot otherwise reproduce.
 */
/*
 * markhcc(spec) - note one of hcc's own register picks
 *
 * The hint carries "<reg> <name>"; only data registers take part in the
 * declaration-order numbering, and the call order IS declaration order.
 */
void
markhcc(spec)
char	*spec;
{
	register int	r;

	if (spec == NULL || spec[0] != 'd')
		return;
	r = D0 + (spec[1] - '0');
	if (r < D3 || r > D7 || dseqn >= 16)
		return;
	dseq[dseqn++] = r;
}

void
markshf(off)
int	off;
{
	register int	i;

	for (i = 0; i < lcnt; i++)
		if (locals[i].offset == off) {
			locals[i].flags |= SHFDECL;
			return;
		}
}

void
clrvar()
{
	register int	i;

	/*
	 * re-initialize the local information
	 */
	for (i=0; i < MAXLOCALS ;i++) {
		locals[i].ref = 0;
		locals[i].reg = -1;
		locals[i].flags = 0;
		locals[i].offset = 0;
		locals[i].size = 0;
	}
	paddr = FALSE;
	rcnt = lcnt = 0;
	shf_mask = 0;
	dperm = 0;
	dseqn = 0;
	for (i = 0; i < 16; i++)
		dmap[i] = 0;
}

/*
 * setreg() - try to "registerize" local variables in the given function
 */
void
setreg(bp)
BLOCK	*bp;
{
	register int	li;

	lcheck(bp);
	lassign();

	for (li = 0; li < lcnt; li++)
		if (locals[li].reg >= 0 && (locals[li].flags & SHFDECL))
			shf_mask |= RM(locals[li].reg);

#ifdef	DEBUG
	if (debug)
		dump_table();
#endif

	if (rcnt > 0) {
		lrewrite(bp);
		shrinkframe(bp);
	}
	if (dperm)
		renumber(bp);
	droplink(bp);

	s_reg += rcnt;		/* keep totals for accounting */
}

/*
 * droplink() - remove an empty stack frame
 *
 * v123 reconstruction: when registerization leaves no A6 references at
 * all (every frame local promoted, no parameters), the original emits
 * frameless code - delete the LINK and every UNLK.
 */
static void
droplink(bp)
BLOCK	*bp;
{
	register BLOCK	*cb;
	register INST	*ci;
	INST		*lnk;

	f_framed = FALSE;
	lnk = findlnk(bp);
	if (lnk == NULL)
		return;
	f_framed = TRUE;

	for (cb = bp; cb != NULL ;cb = cb->next) {
		for (ci = cb->first; ci != NULL ;ci = ci->next) {
			if (ci->opcode == LINK || ci->opcode == UNLK)
				continue;
			if (M(ci->src.amode) >= REGI && M(ci->src.amode) <= REGIDX &&
			    ci->src.areg == A6) {
				if (getenv("DLDBG")) fprintf(stderr, "droplink: src mem a6 op=%d amode=%d\n", ci->opcode, ci->src.amode);
				return;
			}
			if (M(ci->dst.amode) >= REGI && M(ci->dst.amode) <= REGIDX &&
			    ci->dst.areg == A6) {
				if (getenv("DLDBG")) fprintf(stderr, "droplink: dst mem a6 op=%d amode=%d\n", ci->opcode, ci->dst.amode);
				return;
			}
			if (M(ci->src.amode) == REG && ci->src.areg == A6) {
				if (getenv("DLDBG")) fprintf(stderr, "droplink: src REG a6 op=%d\n", ci->opcode);
				return;
			}
			if (M(ci->dst.amode) == REG && ci->dst.areg == A6) {
				if (getenv("DLDBG")) fprintf(stderr, "droplink: dst REG a6 op=%d\n", ci->opcode);
				return;
			}
		}
	}

	for (cb = bp; cb != NULL ;cb = cb->next) {
		for (ci = cb->first; ci != NULL ;) {
			INST *nx = ci->next;
			if (ci->opcode == UNLK ||
			    (ci->opcode == LINK && ci->src.areg == A6))
				delinst(cb, ci);
			ci = nx;
		}
	}
	f_framed = FALSE;
}

/*
 * shrinkframe() - compact the frame after registerization
 *
 * v123 reconstruction: the original compiler never allocated frame
 * slots for register-declared variables, so the remaining locals sit
 * packed from -2.  Our hcc does allocate them; after promotion the
 * holes are closed by shifting every remaining negative-offset A6
 * reference (and the LINK size) up by the promoted bytes above it.
 */
static void
shrinkframe(bp)
BLOCK	*bp;
{
	register BLOCK	*cb;
	register INST	*ci;
	INST		*lnk;
	long	shift;
	int	i, npro;
	long	proff[MAXLOCALS];

	f_framed = FALSE;
	lnk = findlnk(bp);
	if (lnk == NULL)
		return;
	f_framed = TRUE;

	npro = 0;
	for (i=0; i < rcnt ;i++) {
		if (IS_LOCAL(i) && locals[i].size == 2)
			proff[npro++] = locals[i].offset;
	}
	if (npro == 0)
		return;

	for (cb = bp; cb != NULL ;cb = cb->next) {
		for (ci = cb->first; ci != NULL ;ci = ci->next) {
			if (ci->opcode == LINK)
				continue;
			if ((M(ci->src.amode) == REGID || M(ci->src.amode) == REGIDX) &&
			    ci->src.areg == A6 && ci->src.disp < 0) {
				shift = 0;
				for (i=0; i < npro ;i++)
					if (proff[i] > ci->src.disp)
						shift += 2;
				ci->src.disp += shift;
			}
			if ((M(ci->dst.amode) == REGID || M(ci->dst.amode) == REGIDX) &&
			    ci->dst.areg == A6 && ci->dst.disp < 0) {
				shift = 0;
				for (i=0; i < npro ;i++)
					if (proff[i] > ci->dst.disp)
						shift += 2;
				ci->dst.disp += shift;
			}
		}
	}
	lnk->dst.disp += 2 * npro;
	if (lnk->dst.disp > 0)
		lnk->dst.disp = 0;
}

/*
 * lcheck() - scan for local variable references in the given function
 */
static void
lcheck(bp)
BLOCK	*bp;
{
	register int	i;
	register BLOCK	*cb;
	register INST	*ci;

	for (cb = bp; cb != NULL ;cb = cb->next) {
		for (ci = cb->first; ci != NULL ;ci = ci->next) {
			ckref(ci, &ci->src);
			ckref(ci, &ci->dst);
		}
	}

	/*
	 * Now figure out which registers are currently used.
	 */
	/* v123 reconstruction: hcc emits the prologue block LAST (the entry
	 * is a bare bra), so the save mask has to be looked for across the
	 * whole function rather than at the second instruction. */
	omask = 0;
	{
		register BLOCK	*cb;

		for (cb = bp; cb != NULL ;cb = cb->next) {
			for (ci = cb->first; ci != NULL ;ci = ci->next) {
				if (ci->opcode == MOVEM &&
				    ci->dst.amode == (REGI|DEC) &&
				    ci->dst.areg == SP) {
					if (ci->src.amode == REG)
						omask = RM(ci->src.areg);
					else
						omask = stomask(ci->src.astr);
					break;
				}
			}
			if (omask != 0)
				break;
		}
	}
}

/*
 * ckref() - check for a local variable reference
 *
 * If a local variable reference is found, it's added to the table or
 * (if already there) its reference count is incremented. If we're
 * taking its address, note that too.
 */
static void
ckref(ip, op)
INST	*ip;
struct	opnd	*op;
{
	register int	i;
	register int	sz;

	if (op->amode != REGID || op->areg != A6)
		return;

	switch (ip->flags) {
	case LENL:
		sz = 4;
		break;
	case LENW:
		sz = 2;
		break;
	case LENB:
	default:		/* for LEA and PEA */
		sz = 1;
		break;
	}

	/*
	 * is the local variable already in the table?
	 */
	for (i=0; i < lcnt ;i++) {
		if (locals[i].offset == op->disp && locals[i].size == sz) {
			locals[i].ref++;
			break;
		}
	}

	/*
	 * If not in the table, add an entry for it. If we add an entry
	 * here, it must be an alias for one of the entries we got via
	 * the compiler hints.
	 */
	if (i == lcnt) {
		locals[lcnt].offset = op->disp;
		locals[lcnt].size = sz;
		locals[lcnt].flags = 0;
		locals[lcnt].ref = 1;

		lcnt++;
	}

	if (ip->opcode == LEA || ip->opcode == PEA) {
		locals[i].flags = ADDR_TAKEN;
		/*
		 * If we took the address of a parameter, note that
		 * by setting 'paddr'.
		 */
		if (IS_PARM(i))
			paddr = TRUE;
	}
}

/*
 * lassign() - assign local variable to registers
 *
 * Check for aliases, sort the table, and then decide how to assign
 * the local variables to registers.
 */
static void
lassign()
{
	register int	i;
	register int	r;
	int	minlref;	/* min. required references for a local */
	int	minpref;	/* min. required references for a parameter */

	ck_aliases();		/* disqualify any "aliased" references */
	sort_table();		/* and sort by reference count */

	/*
	 * If there were already "movem" instructions, then we should
	 * convert as many locals as possible to registers. If we're
	 * going to have to add the movem's, then we need at least 4
	 * references for this to be worthwhile. The 2 movem instructions
	 * take 8 bytes, and each reference conversion saves 2 bytes.
	 * This analysis optimizes for size.
	 */
	/* v123 reconstruction: HSC's top of March 1990 used fixed thresholds -
	 * SIMCITY.PRG never caches params in d6/d7 and keeps low-reference
	 * temporaries in the frame, which the stock 1/2-once-movem-exists
	 * discounts would have promoted. */
	minlref = 4;
	minpref = 6;

	nmask = omask;

	/*
	 * v123 reconstruction: sortkey() has placed every eligible
	 * register-declared local at the front of the table in source
	 * declaration order; assign registers to that prefix.  The first
	 * ineligible entry ends the walk - no disqualify/re-sort dance.
	 */
	for (i=0, r=D3; r <= D7 && i < lcnt ;) {

		if (omask & RM(r)) {
			r++;
			continue;
		}

		if (!(locals[i].flags & REGDECL))
			break;

		locals[i].reg = r;
		nmask |= RM(r);
		r++;
		i++;
	}
	rcnt = i;

	/*
	 * v123 reconstruction: v121 numbers ALL register-declared variables
	 * in declaration order, but our hcc grabs the low data registers
	 * for the ones it registerizes itself (the last declared).  Work
	 * out the permutation that puts the promoted locals first and
	 * hcc's own picks after them; renumber() applies it.
	 */
	dperm = 0;
	if (rcnt > 0 && (omask & (RM(D3)|RM(D4)|RM(D5)|RM(D6)|RM(D7)))) {
		int	k, r2, mine = 0, want;

		/* dseq holds every register declaration in source order:
		 * hcc's own picks by register number, ours as -1 place-
		 * holders.  Hand out d3.. in that order. */
		want = D3;
		for (k = 0; k < dseqn && want <= D7; k++) {
			if (dseq[k] < 0) {
				if (mine < rcnt)
					dmap[locals[mine++].reg] = want++;
			} else
				dmap[dseq[k]] = want++;
		}
		for (r2 = D3; r2 <= D7; r2++)
			if (dmap[r2] != 0 && dmap[r2] != r2)
				dperm = 1;
	}
}

/*
 * renumber(bp) - apply the pending d-register permutation
 *
 * Only registers that already hold variables are touched, so the scratch
 * registers (d0-d2) and every address register are left alone.
 */
static void
renumber(bp)
BLOCK	*bp;
{
	register BLOCK	*cb;
	register INST	*ci;

	{	/* the masks describe registers too */
		int	om = shf_mask, r;

		shf_mask = 0;
		for (r = D3; r <= D7; r++)
			if (om & RM(r))
				shf_mask |= RM(dmap[r] ? dmap[r] : r);
	}

	for (cb = bp; cb != NULL ;cb = cb->next) {
		for (ci = cb->first; ci != NULL ;ci = ci->next) {
			if (ci->src.amode == REG && ISD(ci->src.areg) &&
			    dmap[ci->src.areg])
				ci->src.areg = dmap[ci->src.areg];
			if (ci->dst.amode == REG && ISD(ci->dst.areg) &&
			    dmap[ci->dst.areg])
				ci->dst.areg = dmap[ci->dst.areg];
			if (M(ci->src.amode) == REGIDX && ISD(ci->src.ireg) &&
			    dmap[ci->src.ireg])
				ci->src.ireg = dmap[ci->src.ireg];
			if (M(ci->dst.amode) == REGIDX && ISD(ci->dst.ireg) &&
			    dmap[ci->dst.ireg])
				ci->dst.ireg = dmap[ci->dst.ireg];
		}
	}
}

/*
 * ck_aliases() - check for aliases in the locals table
 *
 * An alias occurs when two different offsets off of A6 both reference
 * the same local. This can happen when casting to a smaller type. Since
 * these references would be a pain to rewrite, we just bag it.
 */
static void
ck_aliases()
{
	register int	i;
	register int	s;
	register long	d;

	for (i=0; i < lcnt ;i++) {
		d = locals[i].offset;
		s = locals[i].size;

		if (ck_aref(d, s))
			locals[i].flags |= ALIASED;
	}
}

/*
 * ck_aref() - check for an aliased reference
 */
static bool
ck_aref(d, len)
register long	d;
register int	len;
{
	register int	i;

	for (i=0; i < lcnt ;i++) {
		if (locals[i].offset == d && locals[i].size == len)
			continue;

		if (overlaps(d, len, locals[i].offset, locals[i].size)) {
			locals[i].flags |= ALIASED;
			return TRUE;
		}
	}
	return FALSE;
}

static bool
overlaps(d1, s1, d2, s2)
register long	d1, d2;
int		s1, s2;
{
	register long	e1, e2;

	e1 = d1 + s1 - 1;
	e2 = d2 + s2 - 1;

	if (d1 >= d2 && d1 <= e2)	/* d1 inside d2 <=> e2 */
		return TRUE;

	if (e1 >= d2 && e1 <= e2)	/* e1 inside d2 <=> e2 */
		return TRUE;

	return FALSE;
}

static void
sort_table()
{
	register int	i;

	/*
	 * Remove uninteresting references from consideration:
	 *
	 * 1. Variables whose address was taken, or are aliased with another.
	 * 2. Variables that don't fit in a register.
	 */
	for (i=0; i < lcnt ;i++) {
		if (locals[i].flags&(ADDR_TAKEN|ALIASED) || locals[i].size > 4)
			locals[i].ref = -locals[i].ref;
	}

	/*
	 * If paddr is set, remove any parameters from consideration. We
	 * have to do this so that things like printf (that take the address
	 * of a parameter and increment it) don't break. Only if no parameter
	 * addresses are taken, can we consider registerizing any of them.
	 */
	if (paddr) {
		for (i=0; i < lcnt ;i++) {
			if (IS_PARM(i) && (locals[i].ref > 0))
				locals[i].ref = -locals[i].ref;
		}
	}

	do_sort();
}

static long
sortkey(p)
struct	linfo	*p;
{
	/* v123 reconstruction: a register declaration gets its slot even
	 * when the variable is never referenced (unused decls still shift
	 * the register row and the movem mask in SIMCITY.PRG) */
	if (!(p->flags & REGDECL))
		return -0x7fffffffL;
	if (p->offset > 0)		/* parameter: 8(a6) declared first */
		return 0x40000000L - p->offset;
	return p->offset;	/* local: -2 (declared first) sorts ahead of -34 */
}

static void
do_sort()
{
	register int	i;
	struct	linfo	l;

	/*
	 * simple bubble sort
	 *
	 * v123 reconstruction: eligible register-declared locals are
	 * assigned in DECLARATION order (hcc hands out frame offsets in
	 * declaration order, so higher offset = declared earlier), not
	 * by reference count - SIMCITY.PRG's register numbering follows
	 * the source declaration sequence.
	 */
	for (i=0; i < (lcnt-1) ;) {
		if (sortkey(&locals[i]) < sortkey(&locals[i+1])) {
			l = locals[i];
			locals[i] = locals[i+1];
			locals[i+1] = l;
			if (i > 0)
				i--;
		} else
			i++;
	}
}

/*
 * lrewrite() - rewrite the function based on the new register assignments
 *
 * Fixing the references is easy, but we have to fix up (or add) the movem
 * instructions as well. Also, we call addinits() to initialize any registers
 * that will contain parameters.
 */
static void
lrewrite(bp)
BLOCK	*bp;
{
	register int	i;
	register BLOCK	*cb;
	register INST	*ci;

	/*
	 * First, rewrite all the references to the locals that
	 * we've reassigned to registers.
	 */
	for (cb = bp; cb != NULL ;cb = cb->next) {
		for (ci = cb->first; ci != NULL ;ci = ci->next) {
			fixref(&ci->src);
			fixref(&ci->dst);
		}
	}

	/*
	 * If the movem's are there, just find them and fix up the
	 * register specs.
	 */
	ci = bp->first->next;
	if (ci != NULL && ci->opcode == MOVEM) {

		/*
		 * First, add the initialization instructions.
		 *
		 * v123 reconstruction: hcc loads its own register
		 * parameters (movea N(a6),Am) right after the movem;
		 * our inits go after those to match the original order.
		 */
		{
			register INST	*ai = bp->first->next;

			while (ai->next != NULL &&
			       ai->next->opcode == MOVE &&
			       M(ai->next->src.amode) == REGID &&
			       ai->next->src.areg == A6 &&
			       ai->next->src.disp > 0 &&
			       ai->next->dst.amode == REG &&
			       !ISD(ai->next->dst.areg))
				ai = ai->next;
			addinits(bp, ai);
		}

		fixmove(&ci->src);

		for (cb = bp; cb != NULL ;cb = cb->next) {
			if (cb->flags & B_RET) {
				for (ci=cb->last; ci != NULL ;ci=ci->prev) {
					if (ci->opcode == MOVEM) {
						fixmove(&ci->dst);
						return;
					}
				}
			}
		}
		return;
	}

#ifdef	DEBUG
	if (debug)
		printf("adding movem instructions\n");
#endif
	/*
	 * There aren't any movem instructions, so we have to add
	 * them here. What a pain...
	 */
	addmovem(bp, findlnk(bp), TRUE);
	addinits(bp, findlnk(bp)->next);

	for (cb = bp; cb != NULL ;cb = cb->next) {
		if (cb->last->opcode == RTS) {
			for (ci=cb->last; ci != NULL ;ci=ci->prev) {
				if (ci->opcode == UNLK) {
					addmovem(cb, ci, FALSE);
					return;
				}
			}
		}
	}
	/*
	 * Reaching this point would be an error, you'd think. It means
	 * we didn't find the exit from this function. Strangely enough,
	 * this can actually happen in routines with infinite loops.
	 * Since the "return" block isn't reachable, branch optimization
	 * actually removes it. So we can't consider it an error here if
	 * we don't find any "unlk" instruction.
	 */
}

static void
fixmove(op)
struct	opnd	*op;
{
	freeop(op);
	op->amode = ABS;
	op->astr = strsave(masktos(nmask));
}

/*
 * findlnk() - find the LINK instruction in the given block
 *
 * When profiling, the LINK isn't the first instruction in the entry
 * block. This function lets us handle both cases cleanly.
 */
static	INST *
findlnk(bp)
BLOCK	*bp;
{
	INST	*ip;

	for (ip=bp->first; ip != NULL ;ip = ip->next) {
		if (ip->opcode == LINK)
			return ip;
	}
	return NULL;
}

static void
addmovem(bp, ip, is_entry)
BLOCK	*bp;			/* block where we're working */
INST	*ip;			/* instruction before or after the movem */
bool	is_entry;		/* true if we're doing the entry code */
{
	register INST	*ni;
	struct	opnd	*op;
	register int	i;

	if (ip == NULL)		/* no LINK found */
		return;

	/*
	 * Allocate and initialize a new instruction
	 */
	ni = (INST *) alloc(sizeof(INST));

	ni->flags = LENL;
	ni->opcode = MOVEM;
	ni->live = 0;
	ni->rref = ni->rset = 0;

	ni->src.areg = ni->dst.areg = 0;
	ni->src.ireg = ni->dst.ireg = 0;
	ni->src.disp = ni->dst.disp = 0;

	/*
	 * Set up the SP reference
	 */
	op = (is_entry) ? &ni->dst : &ni->src;
	op->amode = (is_entry) ? REGI|DEC : REGI|INC;
	op->areg = SP;

	/*
	 * Set up the register spec operand
	 */
	op = (is_entry) ? &ni->src : &ni->dst;

	op->amode = ABS;
	op->astr = strsave(masktos(nmask));

	/*
	 * If there's only one register being used, we should really
	 * change the operand to be register direct. This way, the
	 * peephole optimization will turn the "movem" into a simple
	 * "move". Since we're adding an instruction here, we really
	 * need to make it as painless as possible.
	 */
	if (rcnt == 1) {
		free(op->astr);
		op->amode = REG;

		for (i=D0; i <= D7 ;i++) {
			if (nmask & RM(i)) {
				op->areg = i;
				break;
			}
		}
	}

	/*
	 * Link the instruction into the block
	 */
	if (is_entry) {
		ni->next = ip->next;	/* link the MOVEM to its neighbors */
		ni->prev = ip;

		ip->next = ni;		/* link its neighbors to the MOVEM */

		if (bp->last == ip)
			bp->last = ni;
		else
			ni->next->prev = ni;
	} else {
		ni->next = ip;		/* link the MOVEM to its neighbors */
		ni->prev = ip->prev;

		ip->prev = ni;		/* link its neighbors to the MOVEM */

		if (bp->first == ip)
			bp->first = ni;
		else
			ni->prev->next = ni;
	}
}

static void
addinits(bp, ip)
BLOCK	*bp;			/* block where we're working */
INST	*ip;			/* instruction before the moves */
{
	register INST	*ni;
	struct	opnd	*op;
	register int	i;

	if (ip == NULL)		/* no LINK found */
		return;

	for (i=0; i < rcnt ;i++) {
		/*
		 * If it's a local variable, we don't have to do anything.
		 */
		if (IS_LOCAL(i))
			continue;

		/*
		 * Allocate and initialize a new instruction
		 */
		ni = (INST *) alloc(sizeof(INST));
	
		switch (locals[i].size) {
		case 1:
			ni->flags = LENB;
			break;
		case 2:
			ni->flags = LENW;
			break;
		case 4:
			ni->flags = LENL;
			break;
		default:
			fprintf(stderr, "Invalid length\n");
			exit(1);
		}

		ni->opcode = MOVE;
		ni->live = 0;
		ni->rref = ni->rset = 0;
		ni->src.ireg = ni->dst.ireg = 0;
	
		/*
		 * Set up the variable reference.
		 */
		ni->src.amode = REGID;
		ni->src.areg  = A6;
		ni->src.disp  = locals[i].offset;
	
		/*
		 * Set up the register spec operand
		 */
		ni->dst.amode = REG;
		ni->dst.areg  = locals[i].reg;
		ni->dst.disp  = 0;

		/*
		 * Link the instruction into the block
		 */
		ni->next = ip->next;	/* link MOVE to its neighbors */
		ni->prev = ip;

		ip->next = ni;		/* link neighbors to the MOVE */

		if (bp->last == ip)
			bp->last = ni;
		else
			ni->next->prev = ni;

		/* v123 reconstruction: the loads come out in declaration
		 * order, so walk the insertion point forward rather than
		 * stacking each new one ahead of the last */
		ip = ni;
	}
}

static void
fixref(op)
struct	opnd	*op;
{
	register int	i;

	if (op->amode != REGID || op->areg != A6)
		return;

	/*
	 * Does the reference need to be changed?
	 */
	for (i=0; i < rcnt ;i++) {
		if (locals[i].offset == op->disp) {
			op->amode = REG;
			op->areg = locals[i].reg;
			return;
		}
		/* v123 reconstruction: hcc truncates a word to a byte by
		 * reading the odd half of its frame slot; once the slot is
		 * a register that is just the register's low byte. */
		if (locals[i].size == 2 &&
		    locals[i].offset + 1 == op->disp) {
			op->amode = REG;
			op->areg = locals[i].reg;
			return;
		}
	}
}

/*
 * stomask() - convert a register list to a mask
 *
 * Convert a string like "Rm-Rn/Ro-Rp" or "Rm-Rn" to the appropriate
 * mask value.
 */
static int
stomask(s)
char	*s;
{
	register int	mask;
	register char	*p;

	mask = dorspec(s);

	for (p=s; *p && *p != '/' ;p++)
		;

	if (*p == '/')
		mask |= dorspec(p+1);

	return mask;
}

/*
 * dorspec() - convert a partial register spec
 *
 * Convert a string like "Rm" or "Rm-Rn" to a mask.
 */
static int
dorspec(s)
register char	*s;
{
	register int	base;
	register int	m, n;
	register int	mask;

	base = (s[0] == 'd') ? D0 : A0;

	m = s[1] - '0' + base;

	if (s[2] != '-')
		return RM(m);

	n = s[4] - '0' + base;

	for (mask=0; m <= n ;m++)
		mask |= RM(m);

	return mask;
}

/*
 * masktos() - convert a register mask to a descriptive string
 *
 * Generates a string of the form "Rm/Rn/Ro/..."
 */
static char *
masktos(mask)
register int	mask;
{
	static	char	buf[64];
	register char	*p = buf;
	register int	r;

	for (r = D0; r <= D7 ;r++) {
		if (mask & RM(r)) {
			if (p != buf)
				*p++ = '/';
			*p++ = 'd';
			*p++ = (r - D0) + '0';
		}
	}
	for (r = A0; r <= A7 ;r++) {
		if (mask & RM(r)) {
			if (p != buf)
				*p++ = '/';
			*p++ = 'a';
			*p++ = (r - A0) + '0';
		}
	}
	*p = '\0';

	return buf;
}

#ifdef	DEBUG
dump_table()
{
	register int	i;

	printf("%d local variables and parameters found\n", lcnt);
	for (i=0; i < lcnt ;i++) {
		printf("len = %d\n", locals[i].size);
		printf("%02d: disp=%3ld, len=%d ref=%2d reg=%s",
			i, locals[i].offset,
			locals[i].size,
			locals[i].ref,
			locals[i].reg >= 0 ? masktos(RM(locals[i].reg)) : "-");
		if (locals[i].flags & ADDR_TAKEN)
			printf(" ADDR_TAKEN");
		if (locals[i].flags & ALIASED)
			printf(" ALIASED");
		printf("\n");
	}
}
#endif
