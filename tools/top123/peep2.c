/* Copyright (c) 1988,1991 by Sozobon, Limited.  Author: Tony Andrews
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
 * 2-instruction peephole optimizations
 */

#include "top.h"
struct opnd dupop();

static bool ipeep2();
static bool widened();
static int  opnd_refs();

/*
 * reached(bp) - does any block branch to or fall into 'bp'?
 */
static	bool
reached(bp)
register BLOCK	*bp;
{
	register BLOCK	*b;

	for (b = fhead; b != NULL; b = b->chain)
		if (b->bcond == bp || b->bfall == bp)
			return TRUE;
	return FALSE;
}


/*
 * nextisret(bp, ip) - TRUE when the next instruction EXECUTED after ip is
 * the function's rts.  Follows the fall-through edge when ip ends its block,
 * so an epilogue kept in a block of its own still counts.
 */
static	bool
nextisret(bp, ip)
BLOCK	*bp;
INST	*ip;
{
	register BLOCK	*b;

	if (ip->next != NULL)
		return ip->next->opcode == RTS;

	for (b = bp->bfall; b != NULL ;b = b->bfall) {
		if (b->first != NULL)
			return b->first->opcode == RTS;
		if (b->bcond != NULL)
			return FALSE;
	}
	return FALSE;
}

/*
 * atepilogue(bp, ip) - is everything after ip just the function epilogue?
 * Skips the movem/unlk that restore the frame and follows the fall-through
 * edge, so a return value computed in the last statement is recognised.
 */
static	bool
atepilogue(bp, ip)
BLOCK	*bp;
INST	*ip;
{
	register INST	*p;
	register BLOCK	*b;

	p = ip->next;
	for (;;) {
		while (p != NULL) {
			if (p->opcode == RTS)
				return TRUE;
			if (p->opcode != MOVEM && p->opcode != UNLK)
				return FALSE;
			p = p->next;
		}
		for (b = bp->bfall; b != NULL ;b = b->bfall) {
			if (b->bcond != NULL)
				return FALSE;
			if (b->first != NULL)
				break;
		}
		if (b == NULL)
			return FALSE;
		bp = b;
		p = b->first;
	}
}

/*
 * ipeep2(bp, i1) - look for 2-instruction optimizations at the given inst.
 */
static	bool
ipeep2(bp, i1)
BLOCK	*bp;
register INST	*i1;
{
	register INST	*i2;		/* the next instruction */
	register INST	*ti2;		/* "temporary" next inst */

	register int	op1, op2;	/* opcodes, for speed */
	register int	sm1, dm1;	/* src, dst amode inst. 1 */
	register int	dr1;		/* dest. reg. inst. 1 */

	i2  = i1->next;
	op1 = i1->opcode;
	op2 = i2->opcode;

	sm1 = i1->src.amode;
	dm1 = i1->dst.amode;
	dr1 = i1->dst.areg;

	/*
	 * v123 reconstruction: a register variable indexes a byte/word
	 * element directly - the via-d0 copy is a staging artifact:
	 *
	 *	move.w	Dv, d0
	 *	op	...0(Am,d0.w)...	=>	op ...0(Am,Dv.w)...
	 *
	 * Dv is a promoted register variable (d3-d7); the op must not
	 * write d0 itself and must not use d0 outside the indexed EA.
	 */
	if (op1 == MOVE && i1->flags == LENW &&
	    sm1 == REG && ISD(i1->src.areg) && i1->src.areg >= D3 &&
	    (nmask & RM(i1->src.areg)) &&
	    dm1 == REG && dr1 == D0 &&
	    !(i2->src.amode == REG && i2->src.areg == D0) &&
	    !(i2->dst.amode == REG && i2->dst.areg == D0)) {
		struct opnd *uop = NULL;

		if (M(i2->src.amode) == REGIDX &&
		    !(i2->src.amode & XLONG) && i2->src.ireg == D0)
			uop = &i2->src;
		else if (M(i2->dst.amode) == REGIDX &&
		    !(i2->dst.amode & XLONG) && i2->dst.ireg == D0)
			uop = &i2->dst;

		if (uop != NULL &&
		    !(M(i2->src.amode) == REGIDX && i2->src.ireg == D0 &&
		      uop != &i2->src) &&
		    !(M(i2->dst.amode) == REGIDX && i2->dst.ireg == D0 &&
		      uop != &i2->dst)) {
			uop->ireg = i1->src.areg;
			delinst(bp, i1);
			DBG(printf("%d ", __LINE__))
			return TRUE;
		}
	}

	/*
	 * Avoid stack fix-ups after a call if possible.
	 */

	if (gflag)
		goto skip_stack_stuff;

	/*
	 *	addq	#4,sp
	 *	... stuff that doesn't use SP ...
	 *	move.l	?,-(sp)		=>	move.l	?,(sp)
	 */
	if (op1 == ADDQ && sm1 == IMM && i1->src.disp == 4 &&
	    dm1 == REG && dr1 == SP) {

		ti2 = i2;
		while (!uses(ti2, SP)) {
			if (ti2->next == NULL)
				goto end2;
			ti2 = ti2->next;
		}

		if (ti2->opcode == MOVE && ti2->flags == LENL &&
		    ti2->dst.amode == (REGI|DEC) && ti2->dst.areg == SP) {
		    	ti2->dst.amode = REGI;
		    	delinst(bp, i1);
		    	DBG(printf("%d ", __LINE__))
		    	return TRUE;
		}
		if (ti2->opcode == CLR && ti2->flags == LENL &&
		    ti2->src.amode == (REGI|DEC) && ti2->src.areg == SP) {
		    	ti2->src.amode = REGI;
		    	delinst(bp, i1);
		    	DBG(printf("%d ", __LINE__))
		    	return TRUE;
		}
	}
end2:

	/*
	 *	addq	#2,sp
	 *	... stuff that doesn't use SP ...
	 *	move.w	?,-(sp)		=>	move.w	?,(sp)
	 */
	if (op1 == ADDQ && sm1 == IMM && i1->src.disp == 2 &&
	    dm1 == REG && dr1 == SP) {

		ti2 = i2;
		while (!uses(ti2, SP)) {
			if (ti2->next == NULL)
				goto end3;
			ti2 = ti2->next;
		}

		if (ti2->opcode == MOVE && ti2->flags == LENW &&
		    ti2->dst.amode == (REGI|DEC) && ti2->dst.areg == SP) {
		    	ti2->dst.amode = REGI;
		    	delinst(bp, i1);
		    	DBG(printf("%d ", __LINE__))
		    	return TRUE;
		}
		if (ti2->opcode == CLR && ti2->flags == LENW &&
		    ti2->src.amode == (REGI|DEC) && ti2->src.areg == SP) {
		    	ti2->src.amode = REGI;
		    	delinst(bp, i1);
		    	DBG(printf("%d ", __LINE__))
		    	return TRUE;
		}
	}
end3:

	/*
	 * v123 reconstruction: v121 skips the argument pop when control
	 * branches straight to a frameless epilogue - the unlk restores
	 * SP anyway:
	 *
	 *	addq	#N, sp		=>	...deleted...
	 *	... no SP use, no calls ...
	 *	bra	Lepi			(Lepi: unlk; rts)
	 */
	if (op1 == ADDQ && sm1 == IMM && dm1 == REG && dr1 == SP) {
		register INST	*ti;
		BLOCK		*tb;

		for (ti = i2; ti != NULL ;ti = ti->next) {
			if (ti->opcode == BRA)
				break;
			if (ti->opcode == JSR || ti->opcode == JMP ||
			    ti->opcode == UNLK || ti->opcode == RTS ||
			    (ti->opcode >= BSR && ti->opcode <= BLE) ||
			    uses(ti, SP))
				break;
		}
		if (ti != NULL && ti->opcode == BRA &&
		    is_astr(ti->src.amode) && ti->src.astr != NULL &&
		    (tb = getsym(ti->src.astr)) != NULL &&
		    tb->first != NULL && tb->first->opcode == UNLK) {
			delinst(bp, i1);
			DBG(printf("%d ", __LINE__))
			return TRUE;
		}
	}

	/*
	 * v123 reconstruction: v121 advances pointers with adda.l -
	 *
	 *	lea	N(Am), Am	=>	adda.l	#N, Am
	 *
	 * (N > 8; addq covers the small cases.)  Only on a register
	 * variable: SIMCITY.PRG has adda.l #N on a3/a4/a5 and nowhere else,
	 * every one of them a pointer being stepped.  An address computed
	 * into a scratch register stays lea - see the matching guard on the
	 * add -> lea rule in peep1.c.
	 */
	if (op1 == LEA && sm1 == REGID &&
	    i1->src.areg == i1->dst.areg &&
	    i1->src.areg >= A3 && i1->src.areg <= A5 &&
	    i1->src.disp > 8) {
		i1->opcode = ADD;
		i1->flags = LENL;
		i1->src.amode = IMM;
		/* disp stays */
		DBG(printf("%d ", __LINE__))
		return TRUE;
	}

	/*
	 * v123 reconstruction: v121 computes a column-pointer element
	 * address arithmetically -
	 *
	 *	movea.l	(Am), Am		ext.l	Dn
	 *	lea	0(Am,Dn.w), Ak	=>	add.l	(Am), Dn
	 *					movea.l	Dn, Ak
	 */
	if (op1 == MOVE && (i1->flags == LENL) &&
	    sm1 == REGI && dm1 == REG && ISA(dr1) &&
	    i1->src.areg == dr1 &&
	    op2 == LEA && M(i2->src.amode) == REGIDX &&
	    i2->src.disp == 0 && i2->src.areg == dr1 &&
	    ISD(i2->src.ireg) &&
	    i2->dst.amode == REG && ISA(i2->dst.areg)) {

		register INST	*ni;
		int	am = dr1;
		int	dn = i2->src.ireg;
		int	ak = i2->dst.areg;

		i1->opcode = EXT;	/* ext.l Dn */
		i1->flags = LENL;
		i1->src.amode = REG;
		i1->src.areg = dn;
		i1->dst.amode = NONE;

		i2->opcode = ADD;	/* add.l (Am),Dn */
		i2->flags = LENL;
		i2->src.amode = REGI;
		i2->src.areg = am;
		i2->src.ireg = 0;
		i2->src.disp = 0;
		i2->dst.amode = REG;
		i2->dst.areg = dn;

		ni = (INST *) alloc(sizeof(INST));
		ni->flags = LENL;	/* movea.l Dn,Ak */
		ni->opcode = MOVE;
		ni->live = i2->live;
		ni->rref = ni->rset = 0;
		ni->src.amode = REG;
		ni->src.areg = dn;
		ni->src.ireg = 0;
		ni->src.disp = 0;
		ni->dst.amode = REG;
		ni->dst.areg = ak;
		ni->dst.ireg = 0;
		ni->dst.disp = 0;
		ni->next = i2->next;
		ni->prev = i2;
		i2->next = ni;
		if (ni->next != NULL)
			ni->next->prev = ni;
		else
			bp->last = ni;

		DBG(printf("%d ", __LINE__))
		return TRUE;
	}

	/*
	 * v123 reconstruction: v121 extends a register variable in place
	 * for a (long) argument push -
	 *
	 *	move.w	Dv, d0			ext.l	Dv
	 *	ext.l	d0		=>	move.l	Dv, -(sp)
	 *	move.l	d0, -(sp)
	 */
	if (op1 == MOVE && i1->flags == LENW &&
	    sm1 == REG && ISD(i1->src.areg) && i1->src.areg >= D3 &&
	    dm1 == REG && dr1 == D0 &&
	    op2 == EXT && (i2->flags & LENL) &&
	    i2->src.amode == REG && i2->src.areg == D0 &&
	    i2->next != NULL && i2->next->opcode == MOVE &&
	    i2->next->flags == LENL &&
	    i2->next->src.amode == REG && i2->next->src.areg == D0 &&
	    i2->next->dst.amode == (REGI|DEC) && i2->next->dst.areg == SP) {

		register INST	*i3 = i2->next;
		int	dv = i1->src.areg;

		i1->opcode = EXT;	/* ext.l Dv */
		i1->flags = LENL;
		i1->src.amode = REG;
		i1->src.areg = dv;
		i1->dst.amode = NONE;

		i2->opcode = MOVE;	/* move.l Dv,-(sp) */
		i2->flags = LENL;
		i2->src.amode = REG;
		i2->src.areg = dv;
		i2->dst.amode = REGI|DEC;
		i2->dst.areg = SP;

		delinst(bp, i3);
		DBG(printf("%d ", __LINE__))
		return TRUE;
	}

	/*
	 * v123 reconstruction: two adjacent words pushed from adjacent
	 * memory go as one long -
	 *
	 *	move.w	N+2(An), -(sp)		move.l	N(An), -(sp)
	 *	move.w	N(An), -(sp)	=>
	 *
	 * Arguments are pushed right to left, so the second push comes from
	 * the lower address, and the pair lands exactly where the long push
	 * would put it.  SIMCITY.PRG has 185 long pushes off a displacement
	 * and does not leave a single adjacent pair unmerged.  Not off the
	 * stack pointer: the first push moves it, so the second operand's
	 * displacement no longer means the same thing.
	 */
	if (op1 == MOVE && (i1->flags & LENW) &&
	    M(i1->src.amode) == REGID && !is_astr(i1->src.amode) &&
	    i1->src.areg != SP &&
	    i1->dst.amode == (REGI|DEC) && i1->dst.areg == SP &&
	    op2 == MOVE && (i2->flags & LENW) &&
	    M(i2->src.amode) == REGID && !is_astr(i2->src.amode) &&
	    i2->src.areg == i1->src.areg &&
	    i2->src.disp == i1->src.disp - 2 &&
	    (i2->src.disp & 1) == 0 &&
	    i2->dst.amode == (REGI|DEC) && i2->dst.areg == SP) {

		i2->flags = LENL;
		delinst(bp, i1);
		DBG(printf("%d ", __LINE__))
		return TRUE;
	}

	/*
	 * v123 reconstruction: a run of address pushes ends with pea (An), not
	 * a register push -
	 *
	 *	pea	N(An)			pea	N(An)
	 *	move.l	An, -(sp)	=>	pea	(An)
	 *
	 * "&r->g_x" has offset zero, so hcc collapses it to pushing the pointer
	 * itself; v121 keeps it in the pea form the neighbouring members use.
	 * Counting SIMCITY.PRG: "pea (An)" occurs 3 times in the whole program
	 * and ALL THREE directly follow a "pea d(An)" on the same register
	 * (obj_calc_offset, win_get, win_calc), while "move.l An,-(sp)" occurs
	 * 107 times with exactly one in that position - inside v_opnvwk, which
	 * is GEM Fast library code and not compiled here.
	 */
	/*
	 * v123 reconstruction: hcc stacks the left operand of a binary
	 * expression and pops it back into a scratch register -
	 *
	 *	move.w	Ds, -(sp)		move.w	Ds, Dv
	 *	... (nothing touches sp) ...  =>	...
	 *	move.w	(sp)+, Dt		<op>.w	Du, Dv
	 *	<op>.w	Du, Dt
	 *	move.w	Dt, Dv
	 *
	 * v121 accumulates in the destination register instead.  SIMCITY.PRG
	 * never leaves an expression temporary on the stack: every
	 * `move.w (sp)+,Dn' in the whole image is a d3 restore in a function
	 * epilogue (36 of them, all move.l (sp)+,d3).
	 */
	if (op1 == MOVE && (i1->flags & LENW) &&
	    i1->src.amode == REG && ISD(i1->src.areg) &&
	    i1->dst.amode == (REGI|DEC) && i1->dst.areg == SP) {
		register INST	*p, *pop, *opi, *mv;
		int		dt, dv, ok;

		pop = NULL;
		for (p = i2; p != NULL ;p = p->next) {
			if (p->opcode == MOVE && (p->flags & LENW) &&
			    p->src.amode == (REGI|INC) && p->src.areg == SP &&
			    p->dst.amode == REG && ISD(p->dst.areg)) {
				pop = p;
				break;
			}
			/* the slot must still be where we left it */
			if (((reg_ref(p) | reg_set(p)) & RM(SP)) != 0)
				break;
		}
		opi = (pop != NULL) ? pop->next : NULL;
		mv  = (opi != NULL) ? opi->next : NULL;
		if (pop != NULL && mv != NULL &&
		    (dt = pop->dst.areg, TRUE) &&
		    (opi->opcode == SUB || opi->opcode == ADD ||
		     opi->opcode == AND || opi->opcode == OR ||
		     opi->opcode == EOR) &&
		    (opi->flags & LENW) &&
		    opi->src.amode == REG && ISD(opi->src.areg) &&
		    opi->src.areg != dt &&
		    opi->dst.amode == REG && opi->dst.areg == dt &&
		    mv->opcode == MOVE && (mv->flags & LENW) &&
		    mv->src.amode == REG && mv->src.areg == dt &&
		    mv->dst.amode == REG && ISD(mv->dst.areg) &&
		    (dv = mv->dst.areg, TRUE) &&
		    dv != dt && dv != opi->src.areg &&
		    (mv->live & RM(dt)) == 0) {

			/* Dv must be free for the whole span */
			ok = 1;
			for (p = i1; p != opi ;p = p->next)
				if (((reg_ref(p) | reg_set(p)) & RM(dv)) != 0) {
					ok = 0;
					break;
				}
			if (ok) {
				i1->dst.amode = REG;
				i1->dst.areg = dv;
				opi->dst.areg = dv;
				delinst(bp, mv);
				delinst(bp, pop);
				DBG(printf("%d ", __LINE__))
				return TRUE;
			}
		}
	}

	/*
	 * v123 reconstruction: hcc zero-extends a byte before widening it,
	 * but when the value is then shifted LEFT into a field that the
	 * following and.l keeps, the cleared bits land outside the mask and
	 * the clear is dead -
	 *
	 *	moveq.l	#0, Dn		...deleted...
	 *	move.b	m, Dn
	 *	moveq.l	#s, Dm
	 *	lsl.l	Dm, Dn
	 *	and.l	#mask, Dn	(mask has no bit at or above 8+s)
	 *
	 * protection_answer's two long shifts are the only sites of this
	 * shape in SIMCITY.PRG, and both drop the clear.  The WORD-shift
	 * form beside them keeps it, which is why this is restricted to a
	 * long shift.
	 */
	if (op1 == MOVEQ && sm1 == IMM && i1->src.disp == 0 &&
	    dm1 == REG && ISD(dr1) &&
	    op2 == MOVE && (i2->flags & LENB) &&
	    i2->dst.amode == REG && i2->dst.areg == dr1 &&
	    i2->src.amode != REG &&
	    i2->next != NULL && i2->next->opcode == MOVEQ &&
	    i2->next->src.amode == IMM &&
	    i2->next->dst.amode == REG && ISD(i2->next->dst.areg) &&
	    i2->next->dst.areg != dr1 &&
	    i2->next->next != NULL &&
	    (i2->next->next->opcode == LSL || i2->next->next->opcode == ASL) &&
	    (i2->next->next->flags & LENL) &&
	    i2->next->next->src.amode == REG &&
	    i2->next->next->src.areg == i2->next->dst.areg &&
	    i2->next->next->dst.amode == REG &&
	    i2->next->next->dst.areg == dr1 &&
	    i2->next->next->next != NULL &&
	    i2->next->next->next->opcode == AND &&
	    (i2->next->next->next->flags & LENL) &&
	    i2->next->next->next->src.amode == IMM &&
	    i2->next->next->next->dst.amode == REG &&
	    i2->next->next->next->dst.areg == dr1) {
		long		sh = i2->next->src.disp;
		unsigned long	mask =
		    (unsigned long)i2->next->next->next->src.disp & 0xffffffffUL;

		if (sh > 0 && sh < 32 &&
		    (sh + 8 >= 32 || (mask >> (sh + 8)) == 0)) {
			delinst(bp, i1);
			DBG(printf("%d ", __LINE__))
			return TRUE;
		}
	}

	if (op1 == PEA && sm1 == REGID && ISA(i1->src.areg) &&
	    op2 == MOVE && i2->flags == LENL &&
	    i2->src.amode == REG && i2->src.areg == i1->src.areg &&
	    i2->dst.amode == (REGI|DEC) && i2->dst.areg == SP) {
		i2->opcode = PEA;
		freeop(&i2->src);
		i2->src.amode = REGI;
		i2->src.areg = i1->src.areg;
		i2->src.disp = 0;
		i2->dst.amode = NONE;
		i2->flags = 0;
		DBG(printf("%d ", __LINE__))
		return TRUE;
	}

	/*
	 * v123 reconstruction: v121 pushes an address with pea -
	 *
	 *	lea	N(An), Ax	=>	pea	N(An)
	 *	move.l	Ax, -(sp)
	 *
	 * (Ax dead after.)  Any base register, not just the frame pointer:
	 * SIMCITY.PRG has pea N(An) on a0, a3, a4 and a6, and never leaves
	 * this pair unfolded.
	 */
	if (op1 == LEA && sm1 == REGID && ISA(i1->src.areg) &&
	    dm1 == REG && ISA(dr1) &&
	    op2 == MOVE && i2->flags == LENL &&
	    i2->src.amode == REG && i2->src.areg == dr1 &&
	    i2->dst.amode == (REGI|DEC) && i2->dst.areg == SP &&
	    (i2->live & RM(dr1)) == 0) {
		i2->opcode = PEA;
		freeop(&i2->src);
		i2->src = dupop(&i1->src);
		i2->dst.amode = NONE;
		delinst(bp, i1);
		DBG(printf("%d ", __LINE__))
		return TRUE;
	}

	/*
	 * v123 reconstruction: the address of an indexed element passed as an
	 * argument -
	 *
	 *	ext.l	Dn			...deleted...
	 *	add.l	Am, Dn		=>	...deleted...
	 *	movea.l	Dn, Ao			...deleted...
	 *	move.l	Ao, -(sp)		pea	0(Am,Dn.w)
	 *
	 * This is "&array[i]" handed to a call.  The ext.l is what proves the
	 * word index, exactly as in the other indexed rewrites, and Dn and Ao
	 * must both be dead after the push so nothing observes the address
	 * that is no longer formed.
	 */
	if (op1 == EXT && (i1->flags & LENL) &&
	    i1->src.amode == REG && ISD(i1->src.areg) &&
	    op2 == ADD && (i2->flags & LENL) &&
	    i2->src.amode == REG && ISA(i2->src.areg) &&
	    i2->dst.amode == REG && i2->dst.areg == i1->src.areg &&
	    i2->next != NULL && i2->next->opcode == MOVE &&
	    (i2->next->flags & LENL) &&
	    i2->next->src.amode == REG && i2->next->src.areg == i1->src.areg &&
	    i2->next->dst.amode == REG && ISA(i2->next->dst.areg) &&
	    i2->next->next != NULL) {

		register INST	*i3 = i2->next;
		register INST	*i4 = i3->next;
		int	dn = i1->src.areg, am = i2->src.areg, ao = i3->dst.areg;

		if (i4->opcode == MOVE && (i4->flags & LENL) &&
		    i4->src.amode == REG && i4->src.areg == ao &&
		    i4->dst.amode == (REGI|DEC) && i4->dst.areg == SP &&
		    (i4->live & RM(dn)) == 0 && (i4->live & RM(ao)) == 0) {

			i4->opcode = PEA;
			freeop(&i4->src);
			i4->src.amode = REGIDX;
			i4->src.areg = am;
			i4->src.ireg = dn;
			i4->src.disp = 0;
			i4->dst.amode = NONE;
			i4->flags = 0;
			delinst(bp, i1);
			delinst(bp, i2);
			delinst(bp, i3);
			DBG(printf("%d ", __LINE__))
			return TRUE;
		}
	}

	/*
	 * v123 reconstruction: adjacent frame word clears merge -
	 *
	 *	clr.w	-N(a6)		=>	clr.l	-(N+2)(a6)
	 *	clr.w	-(N+2)(a6)
	 */
	if (op1 == CLR && i1->flags == LENW &&
	    M(sm1) == REGID && i1->src.areg == A6 && i1->src.disp < 0 &&
	    op2 == CLR && i2->flags == LENW &&
	    M(i2->src.amode) == REGID && i2->src.areg == A6 &&
	    i2->src.disp == i1->src.disp - 2) {
		i1->flags = LENL;
		i1->src.disp -= 2;
		delinst(bp, i2);
		DBG(printf("%d ", __LINE__))
		return TRUE;
	}

	/*
	 * v123 reconstruction: an index already in d0 indexes the row
	 * directly -
	 *
	 *	ext.l	d0			movea.l	(Am), Ak
	 *	add.l	(Am), d0	=>	???	0(Ak,d0.w)
	 *	movea.l	d0, Ak
	 *	???	(Ak)
	 */
	if (op1 == EXT && (i1->flags & LENL) &&
	    sm1 == REG && i1->src.areg == D0 &&
	    op2 == ADD && (i2->flags & LENL) &&
	    M(i2->src.amode) == REGI && ISA(i2->src.areg) &&
	    (i2->src.amode & (INC|DEC)) == 0 &&
	    i2->dst.amode == REG && i2->dst.areg == D0 &&
	    i2->next != NULL && i2->next->opcode == MOVE &&
	    (i2->next->flags & LENL) &&
	    i2->next->src.amode == REG && i2->next->src.areg == D0 &&
	    i2->next->dst.amode == REG && ISA(i2->next->dst.areg) &&
	    i2->next->next != NULL) {

		register INST	*i3 = i2->next;
		register INST	*i4 = i3->next;
		int	ak = i3->dst.areg;
		struct opnd *uop = NULL;

		if ((i4->live & RM(ak)) == 0 &&
		    /* only for a BYTE element (the 2x overlay maps); the
		     * word map keeps its arithmetic chain */
		    (i4->flags & LENB) &&
		    (i4->next == NULL || (reg_ref(i4->next) & RM(D0)) == 0 ||
		     (reg_set(i4->next) & RM(D0)))) {
			if (i4->src.amode == REGI && i4->src.areg == ak)
				uop = &i4->src;
			else if (i4->dst.amode == REGI && i4->dst.areg == ak)
				uop = &i4->dst;

			if (uop == &i4->src && M(i4->dst.amode) >= REGI &&
			    M(i4->dst.amode) <= REGIDX && i4->dst.areg == ak)
				uop = NULL;
			if (uop == &i4->dst && M(i4->src.amode) >= REGI &&
			    M(i4->src.amode) <= REGIDX && i4->src.areg == ak)
				uop = NULL;
			/* reading the element back into the index register
			 * keeps the chain (the sim_map tile read) */
			if (uop == &i4->src && i4->dst.amode == REG &&
			    i4->dst.areg == D0)
				uop = NULL;

			if (uop != NULL) {
				i2->opcode = MOVE;	/* movea.l (Am), Ak */
				i2->flags = LENL;
				i2->dst.amode = REG;
				i2->dst.areg = ak;

				uop->amode = REGIDX;
				uop->areg = ak;
				uop->ireg = D0;
				uop->disp = 0;

				delinst(bp, i3);
				delinst(bp, i1);
				DBG(printf("%d ", __LINE__))
				return TRUE;
			}
		}
	}

	/*
	 * v123 reconstruction: indexing a pointer that is ALREADY IN AN
	 * ADDRESS REGISTER folds into a single lea, but ONLY when d0 is
	 * reloaded from memory before the address is used -
	 *
	 *	ext.l	d0
	 *	add.l	An, d0		=>	lea	0(An,d0.w), Ak
	 *	movea.l	d0, Ak
	 *	move.w	MEM, d0			move.w	MEM, d0
	 *	...(Ak)...			...(Ak)...
	 *
	 * The guard is not a guess.  Across SIMCITY.PRG this three-instruction
	 * chain appears 25 times and the folded lea 10 times; sorting both by
	 * what happens between the address landing in Ak and Ak being used
	 * separates them:
	 *
	 *	d0 reloaded from MEMORY  3 lea, 0 arithmetic   <- this rule
	 *	Ak used immediately      3 lea, 9 arithmetic
	 *	d0 reloaded from a REG   2 lea, 16 arithmetic
	 *
	 * Only the first is unambiguous, and it is exactly make_flood's two
	 * sites (the third is in hand-written asm).  Folding the other two
	 * groups as well was tried and cost 13-26 functions to win 6.
	 */
	if (op1 == EXT && (i1->flags & LENL) &&
	    sm1 == REG && i1->src.areg == D0 &&
	    op2 == ADD && (i2->flags & LENL) &&
	    i2->src.amode == REG && ISA(i2->src.areg) &&
	    i2->dst.amode == REG && i2->dst.areg == D0 &&
	    i2->next != NULL && i2->next->opcode == MOVE &&
	    (i2->next->flags & LENL) &&
	    i2->next->src.amode == REG && i2->next->src.areg == D0 &&
	    i2->next->dst.amode == REG && ISA(i2->next->dst.areg) &&
	    (i2->next->live & RM(D0)) == 0 &&
	    i2->next->next != NULL) {
		register INST	*i3 = i2->next;
		register INST	*i4 = i3->next;
		int		ak = i3->dst.areg;
		int		sm4 = M(i4->src.amode);

		if (i4->opcode == MOVE &&
		    i4->dst.amode == REG && i4->dst.areg == D0 &&
		    (sm4 == ABS || sm4 == REGI || sm4 == REGID ||
		     sm4 == REGIDX || sm4 == PCD) &&
		    !(sm4 >= REGI && sm4 <= REGIDX && i4->src.areg == ak)) {
			i3->opcode = LEA;
			i3->flags = LENL;
			i3->src.amode = REGIDX;
			i3->src.areg = i2->src.areg;
			i3->src.ireg = D0;
			i3->src.disp = 0;
			delinst(bp, i2);
			delinst(bp, i1);
			DBG(printf("%d ", __LINE__))
			return TRUE;
		}
	}

	/*
	 * v123 reconstruction: a register index into a row pointer
	 * extends in place and the row goes straight into the address
	 * register -
	 *
	 *	move.w	Dv, d0			ext.l	Dv
	 *	ext.l	d0		=>	movea.l	(Am), Ak
	 *	add.l	(Am), d0		adda.l	Dv, Ak
	 *	movea.l	d0, Ak
	 */
	if (op1 == MOVE && i1->flags == LENW &&
	    sm1 == REG && ISD(i1->src.areg) && i1->src.areg >= D3 &&
	    dm1 == REG && dr1 == D0 &&
	    op2 == EXT && (i2->flags & LENL) &&
	    i2->src.amode == REG && i2->src.areg == D0 &&
	    i2->next != NULL && i2->next->opcode == ADD &&
	    (i2->next->flags & LENL) &&
	    M(i2->next->src.amode) == REGI && ISA(i2->next->src.areg) &&
	    (i2->next->src.amode & (INC|DEC)) == 0 &&
	    i2->next->dst.amode == REG && i2->next->dst.areg == D0 &&
	    i2->next->next != NULL && i2->next->next->opcode == MOVE &&
	    (i2->next->next->flags & LENL) &&
	    i2->next->next->src.amode == REG &&
	    i2->next->next->src.areg == D0 &&
	    i2->next->next->dst.amode == REG &&
	    ISA(i2->next->next->dst.areg)) {

		register INST	*i3 = i2->next;
		register INST	*i4 = i3->next;
		int	dv = i1->src.areg;
		int	ak = i4->dst.areg;

		i1->opcode = EXT;		/* ext.l Dv */
		i1->flags = LENL;
		i1->src.amode = REG;
		i1->src.areg = dv;
		i1->dst.amode = NONE;

		i2->opcode = MOVE;		/* movea.l (Am), Ak */
		i2->flags = LENL;
		i2->src = dupop(&i3->src);
		i2->dst.amode = REG;
		i2->dst.areg = ak;

		i3->opcode = ADD;		/* adda.l Dv, Ak */
		i3->flags = LENL;
		freeop(&i3->src);
		i3->src.amode = REG;
		i3->src.areg = dv;
		i3->src.disp = 0;
		i3->dst.amode = REG;
		i3->dst.areg = ak;

		delinst(bp, i4);
		DBG(printf("%d ", __LINE__))
		return TRUE;
	}

	/*
	 * v123 reconstruction: byte-map element addressing.  hcc 1.40
	 * computes column + index through d0; v121 goes through the
	 * address register -
	 *
	 *	[ext.l	Dn]
	 *	move.l	(Am), d0		movea.l	(Am), Ak
	 *	add.l	Dn, d0		=>	adda.l	Dn, Ak       (reads)
	 *	movea.l	d0, Ak		or	...0(Ak,Dn.w) store, ext dropped
	 */
	if (op1 == MOVE && i1->flags == LENL &&
	    sm1 == REGI && dm1 == REG && dr1 == D0 &&
	    op2 == ADD && (i2->flags & LENL) &&
	    i2->src.amode == REG && ISD(i2->src.areg) &&
	    i2->dst.amode == REG && i2->dst.areg == D0 &&
	    i2->next != NULL && i2->next->opcode == MOVE &&
	    i2->next->flags == LENL &&
	    i2->next->src.amode == REG && i2->next->src.areg == D0 &&
	    i2->next->dst.amode == REG && ISA(i2->next->dst.areg)) {

		register INST	*i3 = i2->next;
		register INST	*i4 = i3->next;
		register INST	*pv = i1->prev;
		int	am = i1->src.areg;
		int	dn = i2->src.areg;
		int	ak = i3->dst.areg;

		if (i4 != NULL &&
		    ((i4->opcode == MOVE && i4->flags == LENB &&
		      M(i4->dst.amode) == REGI && i4->dst.areg == ak &&
		      !(M(i4->src.amode) >= REGI && M(i4->src.amode) <= REGIDX &&
		        i4->src.areg == ak)) ||
		     (i4->opcode == CLR && i4->flags == LENB &&
		      M(i4->src.amode) == REGI && i4->src.areg == ak)) &&
		    pv != NULL && pv->opcode == EXT && (pv->flags & LENL) &&
		    pv->src.amode == REG && pv->src.areg == dn) {
			/* byte store: indexed form, ext dropped */
			i1->dst.amode = REG;	/* movea.l (Am),Ak */
			i1->dst.areg = ak;
			if (i4->opcode == CLR) {
				i4->src.amode = REGIDX;
				i4->src.disp = 0;
				i4->src.areg = ak;
				i4->src.ireg = dn;
			} else {
				i4->dst.amode = REGIDX;
				i4->dst.disp = 0;
				i4->dst.areg = ak;
				i4->dst.ireg = dn;
			}
			delinst(bp, i2);
			delinst(bp, i3);
			delinst(bp, pv);
			DBG(printf("%d ", __LINE__))
			return TRUE;
		}

		/* read path: movea + adda */
		i1->dst.amode = REG;		/* movea.l (Am),Ak */
		i1->dst.areg = ak;
		i2->opcode = ADD;		/* adda.l Dn,Ak */
		i2->dst.amode = REG;
		i2->dst.areg = ak;
		delinst(bp, i3);
		DBG(printf("%d ", __LINE__))
		return TRUE;
	}

	/*
	 * v123 reconstruction: v121 emits simple memory-to-memory
	 * assignments directly -
	 *
	 *	move.x	MEM1, d0	=>	move.x	MEM1, MEM2
	 *	move.x	d0, MEM2
	 *
	 * (d0 dead after; both sides plain memory, no side effects.)
	 */
	if (op1 == MOVE && op2 == MOVE &&
	    i1->flags == i2->flags &&
	    (sm1 == ABS || ((M(sm1) == REGI || M(sm1) == REGID) &&
	     (sm1 & (INC|DEC)) == 0)) &&
	    dm1 == REG && dr1 == D0 &&
	    i2->src.amode == REG && i2->src.areg == D0 &&
	    (i2->dst.amode == ABS ||
	     ((M(i2->dst.amode) == REGI || M(i2->dst.amode) == REGID) &&
	      (i2->dst.amode & (INC|DEC)) == 0)) &&
	    (i2->live & RM(D0)) == 0) {
		freeop(&i2->src);
		i2->src = dupop(&i1->src);
		delinst(bp, i1);
		DBG(printf("%d ", __LINE__))
		return TRUE;
	}

	/*
	 * v123 reconstruction: hcc materialises an address it has just
	 * computed by parking it in a scratch address register and copying
	 * that into the one the variable lives in -
	 *
	 *	movea.l	Dn, Am		=>	movea.l	Dn, Ak
	 *	lea	(Am), Ak
	 *
	 * "lea (Am),Ak" is a register copy, so with Am dead afterwards the
	 * pair is one move.  This is what leaves calc_window_work_area's
	 * "add.l #g_window_table,d0 / movea.l d0,a3" the shape the original
	 * has, instead of an indexed lea off a loaded base.
	 */
	if (op1 == MOVE && (i1->flags & LENL) &&
	    dm1 == REG && ISA(dr1) &&
	    op2 == LEA && i2->src.amode == REGI && i2->src.areg == dr1 &&
	    i2->dst.amode == REG && ISA(i2->dst.areg) &&
	    (i2->live & RM(dr1)) == 0) {
		i1->dst.areg = i2->dst.areg;
		delinst(bp, i2);
		DBG(printf("%d ", __LINE__))
		return TRUE;
	}

	/*
	 * v123 reconstruction: v121 keeps a pointer cached in a0 across
	 * adjacent statements - delete a reload of the same location when
	 * nothing has touched a0 in between:
	 *
	 *	movea.l	N(An), a0
	 *	... no a0 writes, no calls ...
	 *	movea.l	N(An), a0	=>	...deleted...
	 *
	 * The base is any address register, not just the frame pointer:
	 * calc_window_work_area reloads w->tree - 22(a3) - for each of the
	 * four object fields it sets, where the original loads it once per
	 * pair.  A store THROUGH a0 in between does not stop it; that was
	 * already true of the a6 form, and matching the original means
	 * assuming the two do not alias.
	 */
	if (op1 == MOVE && (i1->flags == LENL) &&
	    sm1 == REGID && ISA(i1->src.areg) &&
	    dm1 == REG && dr1 == A0) {
		register INST	*ti;
		register BLOCK	*cb = bp;
		int		limit = 30;

		ti = i2;
		while (limit-- > 0) {
			if (ti == NULL)
				break;		/* stay within the block */
			if (ti->opcode == MOVE && ti->flags == LENL &&
			    ti->src.amode == REGID &&
			    ti->src.areg == i1->src.areg &&
			    ti->src.disp == i1->src.disp &&
			    ti->dst.amode == REG && ti->dst.areg == A0) {
				delinst(cb, ti);
				DBG(printf("%d ", __LINE__))
				return TRUE;
			}
			if (ti->opcode == JSR || ti->opcode == BSR ||
			    (ti->opcode >= BRA && ti->opcode <= BLE) ||
			    ti->opcode == JMP ||
			    ti->opcode == RTS || ti->opcode == UNLK ||
			    (ti->dst.amode == REG && ti->dst.areg == A0) ||
			    (ti->opcode == LEA && ti->dst.areg == A0) ||
			    /* the base the reload reads through must survive too */
			    (ti->dst.amode == REG && ti->dst.areg == i1->src.areg) ||
			    (ti->opcode == LEA && ti->dst.areg == i1->src.areg))
				break;
			if (ti->dst.amode != NONE &&
			    M(ti->dst.amode) >= REGI && M(ti->dst.amode) <= REGIDX &&
			    ti->dst.areg == i1->src.areg &&
			    ti->dst.disp == i1->src.disp)
				break;
			ti = ti->next;
		}
	}

	/*
	 * v123 reconstruction: after copying a temp into a register
	 * variable, v121 compares the still-hot temp -
	 *
	 *	move.x	Dn, Dm			move.x	Dn, Dm
	 *	cmp.x	X, Dm		=>	cmp.x	X, Dn
	 */
	if (op1 == MOVE && sm1 == REG && ISD(i1->src.areg) &&
	    dm1 == REG && ISD(dr1) && dr1 != i1->src.areg &&
	    /* a copy into the d0 temp is dead once the compare is
	     * retargeted - the cmp-in-place rule below deletes it */
	    dr1 != D0 &&
	    op2 == CMP && i2->flags == i1->flags &&
	    i2->dst.amode == REG && i2->dst.areg == dr1 &&
	    (i2->src.amode == IMM ||
	     (i2->src.amode == REG && i2->src.areg != dr1))) {
		i2->dst.areg = i1->src.areg;
		DBG(printf("%d ", __LINE__))
		return TRUE;
	}

	/*
	 * v123 reconstruction: a second test of the same frame slot reuses
	 * the value already sitting in d0 -
	 *
	 *	move.x	SLOT, d0		move.x	SLOT, d0
	 *	cmp.x	#a, d0			cmp.x	#a, d0
	 *	...				...
	 *	cmp.x	#b, SLOT	=>	cmp.x	#b, d0
	 *
	 * (nothing between writes d0 or the slot.)
	 */
	if (op1 == MOVE && dm1 == REG && dr1 == D0 &&
	    M(sm1) == REGID && i1->src.areg == A6 &&
	    (i1->flags == LENW || i1->flags == LENL)) {
		register INST	*ti = i2;
		int		limit = 8;
		int		slot = i1->src.disp;
		int		hopped = FALSE;

		while (limit-- > 0) {
			if (ti == NULL) {
				if (hopped || bp->last == NULL ||
				    bp->bfall == NULL)
					break;
				hopped = TRUE;
				ti = bp->bfall->first;
				continue;
			}
			if (ti->opcode == CMP && ti->flags == i1->flags &&
			    ti->src.amode == IMM &&
			    M(ti->dst.amode) == REGID &&
			    ti->dst.areg == A6 && ti->dst.disp == slot) {
				ti->dst.amode = REG;
				ti->dst.areg = D0;
				DBG(printf("%d ", __LINE__))
				return TRUE;
			}
			if (ti->opcode == JSR || ti->opcode == BSR ||
			    ti->opcode == JMP || ti->opcode == RTS ||
			    ti->opcode == UNLK ||
			    /* a compare reads its destination, it does not
			     * write it - only a real write kills d0 */
			    (ti->opcode != CMP && ti->opcode != TST &&
			     ti->dst.amode == REG && ti->dst.areg == D0) ||
			    (M(ti->dst.amode) >= REGI && M(ti->dst.amode) <= REGIDX &&
			     ti->dst.areg == A6 && ti->dst.disp == slot))
				break;
			ti = ti->next;
		}
	}

	/*
	 * v123 reconstruction: the previous instruction already set the flags -
	 *
	 *	op.x	X, Dn			op.x	X, Dn
	 *	tst.x	Dn		=>	...deleted...
	 *
	 * (Only a move.  hcc emits "and.w #m,d0 / tst.w d0" for "(x & m) == 0"
	 * as well, and the original sometimes drops that tst and sometimes
	 * keeps it - do_explosion drops it, edit_window_loop keeps it on the
	 * very same shape, same global, same mask.  Whatever v121 keyed on is
	 * not visible in the instruction stream, and guessing costs more in
	 * edit_window_loop than it gains in do_explosion.)
	 */
	if (op1 == MOVE &&
	    dm1 == REG && ISD(dr1) &&
	    op2 == TST && i2->flags == i1->flags &&
	    i2->src.amode == REG && i2->src.areg == dr1 &&
	    bp->last == i2 && (bp->bcode == BEQ || bp->bcode == BNE)) {
		delinst(bp, i2);
		DBG(printf("%d ", __LINE__))
		return TRUE;
	}

	/*
	 * v123 reconstruction: post-increment addressing -
	 *
	 *	move.l	Am, Dn			...deleted...
	 *	addq.l	#k, Am		=>	...deleted...
	 *	movea.l	Dn, Ao			...deleted...
	 *	???	(Ao)			???	(Am)+
	 *
	 * (k is the operand size; Dn and Ao dead afterwards.)
	 */
	if (op1 == MOVE && (i1->flags & LENL) &&
	    sm1 == REG && ISA(i1->src.areg) &&
	    dm1 == REG && ISD(dr1) &&
	    (op2 == ADDQ || op2 == ADD) && (i2->flags & LENL) &&
	    i2->src.amode == IMM &&
	    i2->dst.amode == REG && i2->dst.areg == i1->src.areg &&
	    i2->next != NULL && i2->next->opcode == MOVE &&
	    (i2->next->flags & LENL) &&
	    i2->next->src.amode == REG && i2->next->src.areg == dr1 &&
	    i2->next->dst.amode == REG && ISA(i2->next->dst.areg) &&
	    i2->next->next != NULL) {

		register INST	*i3 = i2->next;
		register INST	*i4 = i3->next;
		int	am = i1->src.areg;
		int	ao = i3->dst.areg;
		int	size = (i4->flags & LENL) ? 4 :
			       ((i4->flags & LENB) ? 1 : 2);
		struct opnd *uop = NULL;

		if (i2->src.disp == size && (i4->live & RM(ao)) == 0 &&
		    (i4->next == NULL || (reg_ref(i4->next) & RM(dr1)) == 0 ||
		     (reg_set(i4->next) & RM(dr1)))) {
			if (i4->src.amode == REGI && i4->src.areg == ao)
				uop = &i4->src;
			else if (i4->dst.amode == REGI && i4->dst.areg == ao)
				uop = &i4->dst;

			if (uop == &i4->src && M(i4->dst.amode) >= REGI &&
			    M(i4->dst.amode) <= REGIDX && i4->dst.areg == ao)
				uop = NULL;
			if (uop == &i4->dst && M(i4->src.amode) >= REGI &&
			    M(i4->src.amode) <= REGIDX && i4->src.areg == ao)
				uop = NULL;

			if (uop != NULL) {
				uop->amode = REGI|INC;
				uop->areg = am;
				delinst(bp, i3);
				delinst(bp, i2);
				delinst(bp, i1);
				DBG(printf("%d ", __LINE__))
				return TRUE;
			}
		}
	}

	/*
	 * v123 reconstruction: post-increment addressing, the plain case -
	 *
	 *	???.s	.. (Am) ..		???.s	.. (Am)+ ..
	 *	addq.l	#s, Am		=>	...deleted...
	 *
	 * (s is the operand size, and Am appears in exactly one operand.)
	 * The original folds a walk written as a store through a pointer
	 * followed by stepping the pointer; hcc only emits (Am)+ itself for
	 * a "*p++" whose pointer type already matches the operand size.
	 */
	if ((op2 == ADDQ || op2 == ADD) && (i2->flags & LENL) &&
	    i2->src.amode == IMM &&
	    i2->dst.amode == REG && ISA(i2->dst.areg) &&
	    i1->opcode != MOVEM) {
		register int	am = i2->dst.areg;
		int	size = (i1->flags & LENL) ? 4 :
			       ((i1->flags & LENB) ? 1 : 2);
		struct opnd *uop = NULL;
		int	n = 0;

		if (M(i1->src.amode) >= REGI && i1->src.areg == am) {
			uop = &i1->src; n++;
		}
		if (M(i1->dst.amode) >= REGI && i1->dst.areg == am) {
			uop = &i1->dst; n++;
		}
		if (n == 1 && uop->amode == REGI && i2->src.disp == size) {
			uop->amode = REGI|INC;
			delinst(bp, i2);
			DBG(printf("%d ", __LINE__))
			return TRUE;
		}
	}

	/*
	 * v123 reconstruction: pre-decrement addressing -
	 *
	 *	subq.l	#n, Am			...deleted...
	 *	???	(Am)		=>	???	-(Am)
	 *
	 * (n is the operand size, so the two forms address the same word.)
	 */
	if ((op1 == SUBQ || op1 == SUB) && (i1->flags & LENL) &&
	    sm1 == IMM && dm1 == REG && ISA(dr1)) {
		struct opnd *uop = NULL;
		int size = (i2->flags & LENL) ? 4 : ((i2->flags & LENB) ? 1 : 2);

		if (i1->src.disp == size) {
			if (i2->src.amode == REGI && i2->src.areg == dr1)
				uop = &i2->src;
			else if (i2->dst.amode == REGI && i2->dst.areg == dr1)
				uop = &i2->dst;

			if (uop == &i2->src && M(i2->dst.amode) >= REGI &&
			    M(i2->dst.amode) <= REGIDX && i2->dst.areg == dr1)
				uop = NULL;
			if (uop == &i2->dst && M(i2->src.amode) >= REGI &&
			    M(i2->src.amode) <= REGIDX && i2->src.areg == dr1)
				uop = NULL;

			if (uop != NULL) {
				uop->amode = REGI|DEC;
				delinst(bp, i1);
				DBG(printf("%d ", __LINE__))
				return TRUE;
			}
		}
	}

	/*
	 * v123 reconstruction: v121 addresses a fixed element off the
	 * pointer directly rather than through a scratch address reg -
	 *
	 *	lea	N(Am), Ao		...deleted...
	 *	???	(Ao)		=>	???	N(Am)
	 *
	 * (Ao dead after the reference, N a valid displacement.)
	 */
	if (op1 == LEA &&
	    (sm1 == REGID || M(sm1) == REGIDX) && ISA(i1->src.areg) &&
	    dm1 == REG && ISA(dr1) && dr1 != i1->src.areg &&
	    D8OK(i1->src.disp)) {
		register INST	*ti = i2;
		int		limit = 5;

		while (ti != NULL && limit-- > 0) {
			struct opnd *uop = NULL;

			if (ti->src.amode == REGI && ti->src.areg == dr1)
				uop = &ti->src;
			else if (ti->dst.amode == REGI && ti->dst.areg == dr1)
				uop = &ti->dst;

			/* the other operand must not reference Ao either */
			if (uop == &ti->src && M(ti->dst.amode) >= REGI &&
			    M(ti->dst.amode) <= REGIDX && ti->dst.areg == dr1)
				uop = NULL;
			if (uop == &ti->dst && M(ti->src.amode) >= REGI &&
			    M(ti->src.amode) <= REGIDX && ti->src.areg == dr1)
				uop = NULL;

			if (uop != NULL) {
				if ((ti->live & RM(dr1)) != 0)
					break;		/* used again later */
				/* the indexed form folds for byte elements
				 * (char-array walks); wider ones keep the
				 * scratch address register, and so does a
				 * memory-to-memory move (both operands
				 * indexed keeps both leas) */
				if (M(sm1) == REGIDX) {
					struct opnd *oth = (uop == &ti->src)
					    ? &ti->dst : &ti->src;

					if (!(ti->flags & LENB))
						break;
					if (M(oth->amode) >= REGI &&
					    M(oth->amode) <= PCDX)
						break;
					if (oth->amode == ABS)
						break;
				}
				uop->amode = i1->src.amode;
				uop->areg = i1->src.areg;
				uop->ireg = i1->src.ireg;
				uop->disp = i1->src.disp;
				delinst(bp, i1);
				DBG(printf("%d ", __LINE__))
				return TRUE;
			}
			/* stop at anything that could disturb the base, the
			 * index or Ao */
			if ((M(sm1) == REGIDX && ti->dst.amode == REG &&
			     ti->dst.areg == i1->src.ireg) ||
			    ti->opcode == JSR || ti->opcode == BSR ||
			    (ti->opcode >= BSR && ti->opcode <= BLE) ||
			    ti->opcode == JMP || ti->opcode == RTS ||
			    ti->opcode == UNLK ||
			    (ti->dst.amode == REG &&
			     (ti->dst.areg == dr1 || ti->dst.areg == i1->src.areg)) ||
			    (ti->opcode == LEA &&
			     (ti->dst.areg == dr1 || ti->dst.areg == i1->src.areg)))
				break;
			ti = ti->next;
		}
	}

	/*
	 * v123 reconstruction: v121 compares a register variable in
	 * place - the copy into the d0 temp is a staging artifact:
	 *
	 *	move.x	Dv, d0			...deleted...
	 *	cmp.x	X, d0		=>	cmp.x	X, Dv
	 *
	 * (Dv a promoted register variable, d0 dead after the compare.)
	 */
	if (op1 == MOVE && sm1 == REG && ISD(i1->src.areg) &&
	    i1->src.areg >= D3 &&
	    dm1 == REG && dr1 == D0 &&
	    op2 == CMP && i2->flags == i1->flags &&
	    i2->dst.amode == REG && i2->dst.areg == D0 &&
	    !(i2->src.amode == REG && i2->src.areg == D0) &&
	    /* the d0 copy exists only to feed this compare, so the rts
	     * return-value convention does not keep it alive - only an
	     * immediate consumer does */
	    (i2->next == NULL || (reg_ref(i2->next) & RM(D0)) == 0 ||
	     (reg_set(i2->next) & RM(D0)))) {
		i2->dst.areg = i1->src.areg;
		delinst(bp, i1);
		DBG(printf("%d ", __LINE__))
		return TRUE;
	}

	/*
	 * v123 reconstruction: ...but an INDEX that was just copied into a
	 * register variable is written with the VARIABLE's register -
	 *
	 *	move.w	d0, Dn			move.w	d0, Dn
	 *	lea	X, Am		=>	lea	X, Am
	 *	move.b	Y, 0(Am,d0.w)		move.b	Y, 0(Am,Dn.w)
	 *
	 * The whole image contains exactly one indexed EA reachable from such
	 * a copy (load_city's `alert[n] = g_cwd_path[0]', where n is the
	 * strlen just stored into d3) and it names the variable.  Same value
	 * in both registers, so this is a rename.
	 */
	if (op1 == MOVE && (i1->flags & LENW) &&
	    i1->src.amode == REG && i1->src.areg == D0 &&
	    i1->dst.amode == REG && ISD(i1->dst.areg) &&
	    i1->dst.areg >= D0 + 3) {
		register INST	*p;
		register int	k, dn = i1->dst.areg;

		for (p = i2, k = 0; p != NULL && k < 3 ;p = p->next, k++) {
			if (M(p->src.amode) == REGIDX && p->src.ireg == D0) {
				p->src.ireg = dn;
				DBG(printf("%d ", __LINE__))
				return TRUE;
			}
			if (M(p->dst.amode) == REGIDX && p->dst.ireg == D0) {
				p->dst.ireg = dn;
				DBG(printf("%d ", __LINE__))
				return TRUE;
			}
			/* the copy must still be valid when we get there */
			if ((reg_set(p) & (RM(D0) | RM(dn))) != 0)
				break;
		}
	}

	/*
	 * v123 reconstruction: a value copied into a register variable is
	 * COMPARED in d0, the register it is still sitting in -
	 *
	 *	move.x	d0, Dn			move.x	d0, Dn
	 *	cmp.x	X, Dn		=>	cmp.x	X, d0
	 *
	 * Counting SIMCITY.PRG, for the instruction right after such a copy:
	 * a compare against MEMORY reads d0 8 times and Dn never; against an
	 * IMMEDIATE 31 against 1.  A register-register compare gives no
	 * signal (1 each) and `tst' goes the other way (0 against 3), so both
	 * are excluded.  The two registers hold the same value, so this is a
	 * rename, not a transformation.
	 */
	if (op1 == MOVE && (i1->flags & (LENW|LENL)) &&
	    i1->src.amode == REG && i1->src.areg == D0 &&
	    i1->dst.amode == REG && ISD(i1->dst.areg) &&
	    i1->dst.areg >= D0 + 3 &&
	    op2 == CMP && i2->flags == i1->flags &&
	    i2->dst.amode == REG && i2->dst.areg == i1->dst.areg &&
	    (i2->src.amode == IMM || i2->src.amode == (IMM|SYMB) ||
	     M(i2->src.amode) == ABS || M(i2->src.amode) == REGI ||
	     M(i2->src.amode) == REGID)) {
		i2->dst.areg = D0;
		DBG(printf("%d ", __LINE__))
		return TRUE;
	}

	/*
	 * v123 reconstruction: v121 zero-extends a byte load with clr.w -
	 *
	 *	moveq	#0, Dn			clr.w	Dn
	 *	move.b	X, Dn		=>	move.b	X, Dn
	 */
	if (op1 == MOVEQ && sm1 == IMM && i1->src.disp == 0 &&
	    dm1 == REG && ISD(dr1) &&
	    op2 == MOVE && (i2->flags == LENB) &&
	    i2->dst.amode == REG && i2->dst.areg == dr1) {
		register INST	*u;
		register int	i, longuse = 0;

		/* ...but only when the byte is then used as a WORD.  clr.w
		 * leaves bits 16..31 alone, so a LONG use of Dn needs the
		 * moveq - and that is what the original does: 42 clr.w sites
		 * in SIMCITY.PRG all feed a word operation, and the one moveq
		 * that survives (calc_traffic_average's `sum += (long)*traf')
		 * feeds an add.l. */
		for (u = i2->next, i = 0; u != NULL && i < 6 ;u = u->next, i++) {
			if (((reg_ref(u) | reg_set(u)) & RM(dr1)) == 0)
				continue;
			longuse = (u->flags & LENL) != 0;
			break;
		}
		if (!longuse) {
			i1->opcode = CLR;
			i1->flags = LENW;
			i1->src = i1->dst;
			i1->dst.amode = NONE;
			DBG(printf("%d ", __LINE__))
			return TRUE;
		}
	}

	/*
	 * v123 reconstruction: an arithmetic op on a register already set
	 * NZ - the tst hcc adds for the `--n == 0` style compare is
	 * redundant (strnicmp's counted loop):
	 *
	 *	subq.x	#n, Dr			subq.x	#n, Dr
	 *	tst.x	Dr		=>	...deleted...
	 */
	if ((op1 == SUBQ || op1 == ADDQ || op1 == SUB || op1 == ADD) &&
	    (op2 == TST) && (i1->flags == i2->flags) &&
	    i1->dst.amode == REG && ISD(i1->dst.areg) &&
	    i2->src.amode == REG && i2->src.areg == i1->dst.areg &&
	    bp->last == i2 && (bp->bcode == BEQ || bp->bcode == BNE)) {
		delinst(bp, i2);
		DBG(printf("%d ", __LINE__))
		return TRUE;
	}

	/*
	 * v123 reconstruction: eor to memory already sets NZ - v121 never
	 * emits the redundant tst that hcc 1.40 adds for the assignment-
	 * expression test:
	 *
	 *	eori.x	#imm, MEM		eori.x	#imm, MEM
	 *	tst.x	MEM		=>	...deleted...
	 */
	if ((op1 == EOR) && (op2 == TST) &&
	    (i1->flags == i2->flags) &&
	    (sm1 == IMM) &&
	    opeq(&i1->dst, &i2->src)) {
		delinst(bp, i2);
		DBG(printf("%d ", __LINE__))
		return TRUE;
	}

	/*
	 * v123 reconstruction: v121 re-reads an assigned variable before
	 * bit/arith ops in the next statement -
	 *
	 *	move.x	Dn, MEM			move.x	Dn, MEM
	 *	op.x	#imm, Dn	=>	move.x	MEM, Dn
	 *					op.x	#imm, Dn
	 */
	if ((op1 == MOVE) && (sm1 == REG) && ISD(i1->src.areg) &&
	    (dm1 == ABS || (dm1 == REGID && dr1 == A6)) &&
	    (i1->flags == LENW || i1->flags == LENL) &&
	    (op2 == AND || op2 == OR) &&
	    i2->flags == i1->flags &&
	    i2->src.amode == IMM &&
	    i2->dst.amode == REG && i2->dst.areg == i1->src.areg) {

		register INST	*ni;

		ni = (INST *) alloc(sizeof(INST));
		ni->flags = i1->flags;
		ni->opcode = MOVE;
		ni->live = i1->live;
		ni->rref = ni->rset = 0;
		ni->src = dupop(&i1->dst);
		ni->dst.amode = REG;
		ni->dst.areg = i1->src.areg;
		ni->dst.ireg = 0;
		ni->dst.disp = 0;
		ni->next = i2;
		ni->prev = i1;
		i1->next = ni;
		i2->prev = ni;
		DBG(printf("%d ", __LINE__))
		return TRUE;
	}

	/*
	 * v123 reconstruction: fold a larger stack pop into the next push -
	 *
	 *	addq	#N,sp / lea N(sp),sp
	 *	... stuff that doesn't use SP ...
	 *	move.x	?,-(sp)		=>	addq #N-s,sp ... move.x ?,(sp)
	 *
	 * ONLY when the pop needed a lea (N > 8): the addq+store pair is
	 * cheaper than lea+push.  addq-sized pops are never folded - that
	 * would break the word-pair push merges the original relies on.
	 * SIMCITY.PRG pops 10-byte arg frames as addq #8 with the first
	 * word push of the next call fused into a (sp) store.
	 */
	if (op1 == LEA && sm1 == REGID && i1->src.areg == SP &&
	    i1->dst.areg == SP && i1->src.disp > 8) {
		long	popn, pushs, rem;

		popn = i1->src.disp;
		ti2 = i2;
		while (!uses(ti2, SP)) {
			if (ti2->next == NULL)
				goto end3b;
			ti2 = ti2->next;
		}
		if ((ti2->opcode == MOVE &&
		     (ti2->flags == LENW || ti2->flags == LENL) &&
		     ti2->dst.amode == (REGI|DEC) && ti2->dst.areg == SP) ||
		    (ti2->opcode == CLR &&
		     (ti2->flags == LENW || ti2->flags == LENL) &&
		     ti2->src.amode == (REGI|DEC) && ti2->src.areg == SP)) {
			pushs = (ti2->flags == LENL) ? 4 : 2;
			rem = popn - pushs;
			/* v121 fuses only when the residual pop is exactly
			 * the addq maximum */
			if (rem == 8) {
				if (ti2->opcode == MOVE)
					ti2->dst.amode = REGI;
				else
					ti2->src.amode = REGI;
				i1->opcode = ADDQ;
				i1->flags = LENL;
				i1->src.amode = IMM;
				i1->src.disp = rem;
				i1->dst.amode = REG;
				i1->dst.areg = SP;
				DBG(printf("%d ", __LINE__))
				return TRUE;
			}
		}
	}
end3b:

	/*
	 * v123 reconstruction: merge adjacent word pushes into one long push.
	 * SIMCITY.PRG pushes constant word-argument pairs as a single move.l
	 * (e.g. movew #320 + movew #200 => movel #0x14000C8) and adjacent
	 * frame words as one move.l N(a6); paired clr.w -(sp) become clr.l.
	 * The stack image is byte-identical in every case.
	 */

	/*
	 *	move.w	#b, -(sp)		...deleted...
	 *	move.w	#a, -(sp)	=>	move.l	#(a<<16)|b, -(sp)
	 */
	if (op1 == MOVE && i1->flags == LENW && sm1 == IMM &&
	    dm1 == (REGI|DEC) && dr1 == SP &&
	    op2 == MOVE && i2->flags == LENW && i2->src.amode == IMM &&
	    i2->dst.amode == (REGI|DEC) && i2->dst.areg == SP) {
		i2->src.disp = ((long)(i2->src.disp & 0xffff) << 16) |
		               ((long)i1->src.disp & 0xffff);
		i2->flags = LENL;
		delinst(bp, i1);
		DBG(printf("%d ", __LINE__))
		return TRUE;
	}

	/*
	 *	clr.w	-(sp)			...deleted...
	 *	clr.w	-(sp)		=>	clr.l	-(sp)
	 */
	if (op1 == CLR && i1->flags == LENW &&
	    i1->src.amode == (REGI|DEC) && i1->src.areg == SP &&
	    op2 == CLR && i2->flags == LENW &&
	    i2->src.amode == (REGI|DEC) && i2->src.areg == SP) {
		i2->flags = LENL;
		delinst(bp, i1);
		DBG(printf("%d ", __LINE__))
		return TRUE;
	}

	/*
	 *	move.w	X+2(a6), -(sp)		...deleted...
	 *	move.w	X(a6), -(sp)	=>	move.l	X(a6), -(sp)
	 */
	if (op1 == MOVE && i1->flags == LENW &&
	    (i1->src.amode == REGID || i1->src.amode == REGI) &&
	    ISA(i1->src.areg) && i1->src.areg != SP &&
	    dm1 == (REGI|DEC) && dr1 == SP &&
	    op2 == MOVE && i2->flags == LENW &&
	    (i2->src.amode == REGID || i2->src.amode == REGI) &&
	    i2->src.areg == i1->src.areg &&
	    (i2->src.amode == REGI ? 0 : i2->src.disp) + 2 ==
	    (i1->src.amode == REGI ? 0 : i1->src.disp) &&
	    i2->dst.amode == (REGI|DEC) && i2->dst.areg == SP) {
		i2->flags = LENL;
		if (i2->src.amode == REGI)
			i2->src.disp = 0;
		delinst(bp, i1);
		DBG(printf("%d ", __LINE__))
		return TRUE;
	}

	/*
	 * v123 reconstruction:
	 *
	 *	subq.x	#n, An			...deleted...
	 *	move.x	X, (An)		=>	move.x	X, -(An)
	 *
	 * where n matches the operand size and An is not SP.  SIMCITY.PRG
	 * is full of the fused form (e.g. move.b #77,-(a4)); stock top
	 * leaves the subq/move pair.  Only simple sources are accepted so
	 * the transformation cannot interact with An addressing in X.
	 */
	if (op1 == SUBQ && sm1 == IMM && dm1 == REG && ISA(dr1) && dr1 != SP &&
	    i2->opcode == MOVE && i2->dst.amode == REGI && i2->dst.areg == dr1 &&
	    (i2->src.amode == IMM || i2->src.amode == REG) &&
	    ((i2->flags == LENB && i1->src.disp == 1) ||
	     (i2->flags == LENW && i1->src.disp == 2) ||
	     (i2->flags == LENL && i1->src.disp == 4))) {
		i2->dst.amode = REGI|DEC;
		delinst(bp, i1);
		DBG(printf("%d ", __LINE__))
		return TRUE;
	}

skip_stack_stuff:

	/*
	 * Avoid "tst" instructions following instructions that
	 * set the Z flag.
	 */

	/*
	 * v123 reconstruction:
	 *
	 *	jsr	_f			jsr	_f
	 *	tst.w	d0		=>	...deleted...
	 *
	 * The Sozobon convention: compiled functions return with the
	 * condition codes set on d0 (the return value's final move sets
	 * them and movem/unlk/rts preserve them).  SIMCITY.PRG tests
	 * call results with no tst throughout (fp_cmp chains etc.).
	 */
	if ((op1 == JSR || op1 == BSR) && op2 == TST &&
	    (i2->flags & LENW) &&
	    i2->src.amode == REG && i2->src.areg == D0 &&
	    is_astr(i1->src.amode) && i1->src.astr != NULL &&
	    strcmp(i1->src.astr, "_fp_cmp") == 0) {
		delinst(bp, i2);
		DBG(printf("%d ", __LINE__))
		return TRUE;
	}

	/*
	 * v123 reconstruction: with the tst gone (above), a conditional
	 * branch on a call result compiles the way v121's hcc emitted it -
	 * the relational is materialized:
	 *
	 *	jsr	_f			jsr	_f
	 *	addq.l	#n, sp			addq.l	#n, sp
	 *	tst.w	d0		=>	sCC'	d1
	 *	bCC	L			and.w	#1, d1
	 *					beq	L
	 *
	 * where CC' is the inverse of the (skip-)branch CC.  fp_cmp chains
	 * throughout SIMCITY.PRG have this exact shape.
	 */
	if (op1 == ADDQ && sm1 == IMM && dm1 == REG && dr1 == SP &&
	    op2 == TST && (i2->flags & LENW) &&
	    i2->src.amode == REG && i2->src.areg == D0 &&
	    i1->prev != NULL &&
	    (i1->prev->opcode == JSR || i1->prev->opcode == BSR) &&
	    is_astr(i1->prev->src.amode) && i1->prev->src.astr != NULL &&
	    strcmp(i1->prev->src.astr, "_fp_cmp") == 0 &&
	    i2 == bp->last && bp->bcode >= 0) {

		int scc = -1;
		switch (bp->bcode) {
		case BLE: scc = SGT; break;
		case BGE: scc = SLT; break;
		case BLT: scc = SGE; break;
		case BGT: scc = SLE; break;
		case BEQ: scc = SNE; break;
		case BNE: scc = SEQ; break;
		}
		if (scc >= 0) {
			register INST *ni;

			/* tst.w d0 -> sCC' d1 */
			i2->opcode = scc;
			i2->flags = 0;
			i2->src.amode = REG;
			i2->src.areg = D0 + 1;
			i2->dst.amode = 0;

			/* append and.w #1,d1 */
			ni = (INST *) malloc(sizeof(INST));
			*ni = *i2;
			ni->opcode = AND;
			ni->flags = LENW;
			ni->src.amode = IMM;
			ni->src.disp = 1;
			ni->dst.amode = REG;
			ni->dst.areg = D0 + 1;
			ni->prev = i2;
			ni->next = NULL;
			i2->next = ni;
			bp->last = ni;

			bp->bcode = BEQ;
			DBG(printf("%d ", __LINE__))
			return TRUE;
		}
	}


	/*
	 *	move.x	X, Y		=>	move.x	X, Y
	 *	tst.x	X or Y			...deleted...
	 *	beq/bne				beq/bne
	 *
	 *	Where Y is not An, because "movea" doesn't set the
	 *	zero flag.
	 */
	if (bp->last == i2 && (bp->bcode == BEQ || bp->bcode == BNE) &&
	    op1 == MOVE && op2 == TST &&
	    i1->flags == i2->flags) {

		/*
		 * If pre-decrement is set on the dest. of the move,
		 * don't let that screw up the operand comparison.
		 */
		if (dm1 & DEC)
			dm1 &= ~DEC;

		/* v123 reconstruction: when the tst names the move's SOURCE
		 * rather than its destination, the original drops it only if
		 * that source is a register.  map_scan has "move.w d5,MEM /
		 * tst.w d5" and loses the tst; blink_map_cursor has "move.w
		 * (a3),-6(a6) / tst.w (a3)" and keeps it.  Re-reading memory is
		 * evidently not something v121 would optimise away, even though
		 * the flags are the same either way. */
		if (opeq(&i1->dst, &i2->src) ||
		    (opeq(&i1->src, &i2->src) && i1->src.amode == REG)) {
			if (dm1 != REG || ISD(dr1)) {
			    	delinst(bp, i2);
			    	DBG(printf("%d ", __LINE__))
			    	return TRUE;
			}
		}
	}

	/*
	 *	and.x	X, Y		=>	and.x	X, Y
	 *	tst.x	X or Y			...deleted...
	 *	beq/bne				beq/bne
	 *
	 *	Where Y is not An, because "movea" doesn't set the
	 *	zero flag.
	 */
	if (FALSE &&	/* v123 reconstruction: v121's top had no and+tst
			 * rule - hcc emits the tst only for explicit ==0
			 * comparisons and not for !(x & M) truthiness, in
			 * v121 and 1.40 alike; the recon sources carry the
			 * original's choice per site */
	    bp->last == i2 && (bp->bcode == BEQ || bp->bcode == BNE) &&
	    op1 == AND && op2 == TST &&
	    i1->flags == i2->flags) {

		/*
		 * If pre-decrement is set on the dest. of the move,
		 * don't let that screw up the operand comparison.
		 */
		if (dm1 & DEC)
			dm1 &= ~DEC;

		if (opeq(&i1->dst, &i2->src) || opeq(&i1->src, &i2->src)) {
			if (dm1 != REG || ISD(dr1)) {
			    	delinst(bp, i2);
			    	DBG(printf("%d ", __LINE__))
			    	return TRUE;
			}
		}
	}

	/*
	 *	ext.x	Dn		=>	ext.x	Dn
	 *	tst.x	Dn			...deleted...
	 *	beq/bne				beq/bne
	 *
	 *	Where Y is not An, because "movea" doesn't set the
	 *	zero flag.
	 */
	if (bp->last == i2 && (bp->bcode == BEQ || bp->bcode == BNE) &&
	    op1 == EXT && op2 == TST &&
	    i1->flags == i2->flags) {

		if (sm1 == REG && ISD(i1->src.areg) &&
		    i2->src.amode == REG && i1->src.areg == i2->src.areg) {
		    	delinst(bp, i2);
		    	DBG(printf("%d ", __LINE__))
		    	return TRUE;
		}
	}

	/*
	 *	move.?	X, Dn		=>	move.?	X, Dn
	 *	ext.?	Dn			...deleted...
	 *	beq/bne				beq/bne
	 *
	 *	Where Dn is dead after the "ext".
	 */
	if (bp->last == i2 && (bp->bcode == BEQ || bp->bcode == BNE) &&
	    op1 == MOVE && op2 == EXT) {

		if (dm1 == REG && ISD(dr1) &&
		    i2->src.amode == REG && dr1 == i2->src.areg) {
			if ((i2->live & RM(i2->src.areg)) == 0) {
				delinst(bp, i2);
			    	DBG(printf("%d ", __LINE__))
		 		return TRUE;
			}
		}
	}

	/*
	 *	ext.l	Dm		=>	...deleted...
	 *	tst.l	Dm			tst.w	Dm
	 *
	 *	where Dm is dead after the "tst".
	 */
	if (op1 == EXT && op2 == TST &&
	    ((i1->flags & LENL) != 0) &&  ((i2->flags & LENL) != 0) &&
	    (i1->src.areg == i2->src.areg) && ISD(i1->src.areg)) {

		if ((i2->live & RM(i2->src.areg)) == 0) {
			i2->flags = LENW;
			delinst(bp, i1);
		    	DBG(printf("%d ", __LINE__))
			return TRUE;
		}
	}

	/*
	 *	ext.l	Dm		=>	...deleted...
	 *	???	N(An,Dm.l), ??		???	N(An,Dm.w), ??
	 *
	 *	Where Dm is dead
	 */
	if ((op1 == EXT) && (i1->flags & LENL) &&
	    (i2->src.amode == (REGIDX|XLONG)) &&
	    (i1->src.areg == i2->src.ireg)) {

		if ((i2->live & RM(i1->src.areg)) == 0) {
			i2->src.amode &= ~XLONG;
			delinst(bp, i1);
		    	DBG(printf("%d ", __LINE__))
			return TRUE;
		}
	}

	/*
	 *	ext.l	Dm		=>	...deleted...
	 *	???	??, N(An,Dm.l)		???	??, N(An,Dm.w)
	 *
	 *	Where Dm is dead
	 */
	if ((op1 == EXT) && (i1->flags & LENL) &&
	    (i2->dst.amode == (REGIDX|XLONG)) &&
	    (i1->src.areg == i2->dst.ireg)) {

		if ((i2->live & RM(i1->src.areg)) == 0) {
			i2->dst.amode &= ~XLONG;
			delinst(bp, i1);
		    	DBG(printf("%d ", __LINE__))
			return TRUE;
		}
	}

	/*
	 * Avoid intermediate registers.
	 */

	/*
	 *	move.x	X, Dm		=>	INST.x	X, Dn
	 *	INST.x	Dm, Dn
	 *
	 *	where Dm is dead, and INST is one of: add, sub, and, or, cmp
	 */
	if ((op1 == MOVE) &&
	    ((op2==ADD)||(op2==SUB)||(op2==AND)||(op2==OR)||(op2==CMP)) &&
	    (i1->flags == i2->flags) &&
	    (dm1 == REG) && ISD(dr1) &&
	    (i2->src.amode == REG) && ISD(i2->src.areg) &&
	    (dr1 == i2->src.areg) &&
	    (i2->dst.amode == REG) && ISD(i2->dst.areg)) {

		if ((i2->live & RM(i2->src.areg)) == 0) {

			i1->opcode = i2->opcode;
			i1->dst.areg = i2->dst.areg;

			delinst(bp, i2);
		    	DBG(printf("%d ", __LINE__))
			return TRUE;
		}
	}

	/*
	 * v123 reconstruction: name the variable, not the scratch copy -
	 *
	 *	move.x	d0, Dv			move.x	d0, Dv
	 *	OP.x	d0, X		=>	OP.x	Dv, X
	 *
	 * hcc stores a call result into the variable and immediately reloads
	 * it; once the reload is gone (see "Silly moves" below) the consumer
	 * is left reading the scratch register, while the original reads the
	 * variable.  Same length, different encoding.  Only when the
	 * instruction does not write d0 and d0 is dead after it, so the two
	 * registers are interchangeable at that point.
	 *
	 * Arithmetic and compares only.  Applied to a move as well it fights
	 * the rules that forward a value into a push - each rewrites what the
	 * other just changed, and top never reaches a fixed point.
	 */
	if (op1 == MOVE && sm1 == REG && i1->src.areg == D0 &&
	    dm1 == REG && ISD(dr1) && dr1 >= D3 &&
	    (op2 == ADD || op2 == SUB || op2 == AND || op2 == OR) &&
	    i2->flags == i1->flags &&
	    !(i2->dst.amode == REG && i2->dst.areg == D0 &&
	      i2->opcode != CMP && i2->opcode != TST) &&
	    (i2->live & RM(D0)) == 0) {

		int hit = 0;

		if (i2->src.amode == REG && i2->src.areg == D0 &&
		    !(i2->dst.amode == REG && i2->dst.areg == dr1)) {
			i2->src.areg = dr1;
			hit = 1;
		}
		if (hit) {
			DBG(printf("%d ", __LINE__))
			return TRUE;
		}
	}

	/*
	 * v123 reconstruction: a value just stored is compared in the REGISTER,
	 * not read back out of memory -
	 *
	 *	move.w	Dn, M			move.w	Dn, M
	 *	cmp.w	#k, M		=>	cmp.w	#k, Dn
	 *
	 * hcc re-reads the destination; v121 compares what it still has.
	 * Counting SIMCITY.PRG: a store followed by an immediate compare tests
	 * the register 13 times and the memory 3 times.
	 */
	if (op1 == MOVE && sm1 == REG && ISD(i1->src.areg) &&
	    /* Only a store THROUGH A POINTER - a struct member, like
	     * "w->handle" in create_window.  Stores to a global or a frame
	     * slot re-read: gem_init, do_ship_sprite and do_road_tile all
	     * compare the memory back, which is what the 3 counter-examples
	     * in the count are. */
	    (M(dm1) == REGI || M(dm1) == REGID || M(dm1) == REGIDX) &&
	    ISA(i1->dst.areg) && i1->dst.areg != A6 && i1->dst.areg != SP &&
	    (i1->dst.amode & (INC|DEC)) == 0 &&
	    op2 == CMP && i2->flags == i1->flags &&
	    i2->src.amode == IMM && opeq(&i1->dst, &i2->dst)) {
		freeop(&i2->dst);
		i2->dst.amode = REG;
		i2->dst.areg = i1->src.areg;
		i2->dst.disp = 0;
		DBG(printf("%d ", __LINE__))
		return TRUE;
	}

	/*
	 * Silly moves
	 */

	/*
	 *	move.x	X, Y		=>	move.x	X, Y
	 *	move.x	Y, X
	 */
	if (	/* v123 reconstruction: v121 deletes the reload only for
		 * register destinations - memory assignments re-read
		 * (SIMCITY.PRG keeps store+reload for frame/global vars) */
	    (op1 == MOVE) && (op2 == MOVE) &&
	    (i1->dst.amode == REG) &&
	    (i1->flags == i2->flags) &&
	    opeq(&i1->src, &i2->dst) && opeq(&i1->dst, &i2->src) &&
	    ((i1->src.amode & (INC|DEC)) == 0) &&
	    ((i1->dst.amode & (INC|DEC)) == 0)) {

	     	delinst(bp, i2);
	    	DBG(printf("%d ", __LINE__))
	     	return TRUE;
	}

	/*
	 * v123 reconstruction: spend a kept reload on the next zero test -
	 *
	 *	move.w	Dn, M			move.w	Dn, M
	 *	move.w	M, Dn			...deleted...
	 *	cmp.w	#k, Dn		=>	cmp.w	#k, Dn
	 *	bcc	L			bcc	L
	 * L2:	tst.w	Dn		     L2:	move.w	M, Dn
	 *
	 * The rule above keeps store+reload for a memory destination, which
	 * is what v121 does.  But hcc loads a switch value once and tests it
	 * against zero with tst, while SIMCITY.PRG lets the reload carry
	 * those flags instead - the same two instructions, two bytes shorter.
	 *
	 * The reload is a no-op on every path out of this block (Dn already
	 * holds M), so it may move into a successor as long as that successor
	 * is reached from nowhere else and nothing in between disturbs either
	 * Dn or M.  Empty blocks that nothing reaches are label stubs bopt
	 * left behind, and do not count as a way in.
	 */
	if ((op1 == MOVE) && (op2 == MOVE) &&
	    (i1->flags & LENW) && (i2->flags & LENW) &&
	    i1->src.amode == REG && ISD(i1->src.areg) &&
	    M(i1->dst.amode) == REGID && !is_astr(i1->dst.amode) &&
	    opeq(&i1->src, &i2->dst) && opeq(&i1->dst, &i2->src)) {
		register int	dn = i1->src.areg;
		register INST	*ti;
		register BLOCK	*b, *tb;
		int		k;

		for (k = 0; k < 2; k++) {
			int	preds = 0;

			tb = k ? bp->bcond : bp->bfall;
			if (tb == NULL || tb->first == NULL ||
			    (tb->flags & B_ISREACHED))
				continue;
			if (tb->first->opcode != TST ||
			    (tb->first->flags & LENW) == 0 ||
			    tb->first->src.amode != REG ||
			    tb->first->src.areg != dn)
				continue;

			/* nothing after the reload may disturb Dn or M */
			for (ti = i2->next; ti != NULL; ti = ti->next)
				if ((reg_set(ti) & RM(dn)) != 0 ||
				    opeq(&ti->dst, &i1->dst))
					break;
			if (ti != NULL)
				continue;

			/* and this block must be the only way in */
			for (b = fhead; b != NULL; b = b->chain) {
				int	c = (b->bcond == tb) + (b->bfall == tb);

				if (c == 0)
					continue;
				if (b->first == NULL && !reached(b))
					continue;	/* dead label stub */
				preds += c;
			}
			if (preds != 1)
				continue;

			tb->first->opcode = MOVE;
			tb->first->flags = LENW;
			tb->first->src = i1->dst;
			tb->first->dst.amode = REG;
			tb->first->dst.areg = dn;
			tb->first->dst.disp = 0;
			delinst(bp, i2);
			DBG(printf("%d ", __LINE__))
			return TRUE;
		}
	}

	/*
	 *	move.x	X, Y		=>	move.x	X, Rn
	 *	move.x	Y, Rn			move.x	Rn, Y
	 *
	 *	where Y isn't INC or DEC, and isn't register direct
	 *	and Y doesn't depend on Rn
	 */
	if ((op1 == MOVE) && (op2 == MOVE) && (i2->dst.amode == REG) &&
	    /* v123: v121 never performs this swap at all.  SIMCITY.PRG has the
	     * plain store-then-reload 15 times (14 from a register, one from an
	     * immediate) and the swapped form nowhere, so the rewrite can only
	     * move us away from the original. */
	    0 &&
	    (sm1 == REG || M(sm1) == IMM) &&
	    opeq(&i1->dst, &i2->src) && ((i1->dst.amode & (INC|DEC)) == 0) &&
	    (i1->flags == i2->flags) && (i1->dst.amode != REG) &&
	    !uses(i1, i2->dst.areg)) {

		freeop(&i1->dst);
		i1->dst = i2->dst;
		i2->dst = i2->src;
		i2->src = i1->dst;

	    	DBG(printf("%d ", __LINE__))
		return TRUE;
	}

	/*
	 *	move.x	Dm, X		=>	move.x	Dm, X
	 *	move.x	X, Y			move.x	Dm, Y
	 *
	 * Where 'x' is the same, and 'X' has no side-effects.
	 */
	if (FALSE &&	/* v123 reconstruction: v121 never propagated the
			 * copy source - SIMCITY.PRG re-reads the register
			 * variable (move d0,d5 + move d5,-(sp)) */
	    (op1 == MOVE) && (op2 == MOVE) &&
	    (sm1 == REG) && ISD(i1->src.areg) &&
	    (i1->flags == i2->flags) && opeq(&i1->dst, &i2->src) &&
	    ((dm1 & (DEC|INC)) == 0)) {


		freeop(&i2->src);
		i2->src = i1->src;
	    	DBG(printf("%d ", __LINE__))
	     	return TRUE;
	}

	/*
	 *	move.?	Rm, Rn		=>	move.?	Rm, Rn
	 *	... stuff ...			... stuff ...
	 *	move.?	Rm, Rn
	 *
	 *	where "stuff" doesn't set Rm or Rn. Also make sure that
	 *	the second move isn't followed by a conditional branch.
	 *	In that case leave everything alone since the branch
	 *	probably relies on flags set by the move.
	 */
	if ((op1 == MOVE) && (sm1 == REG) && (dm1 == REG)) {
		int	s1 = i1->src.areg;	/* source reg of inst. 1 */

		ti2 = i2;
		while (ti2 != NULL && !sets(ti2, s1) && !sets(ti2, dr1)) {

			if ((ti2->opcode==MOVE) && (i1->flags==ti2->flags) &&
			    (ti2->src.amode==REG) && (ti2->dst.amode==REG) &&
			    (i1->src.areg == ti2->src.areg) &&
			    (i1->dst.areg == ti2->dst.areg) &&
			    ((bp->last != ti2) || (bp->bcond == NULL)) ) {

			     	delinst(bp, ti2);
			    	DBG(printf("%d ", __LINE__))
			     	return TRUE;
			}
			ti2 = ti2->next;
		}
	}

	/*
	 *	move.l	Am, Dn		=>	move.l	Am, Ao
	 *	... stuff ...			... stuff ...
	 *	move.l	Dn, Ao
	 *
	 *	where "stuff" doesn't set Dn.
	 */
	if ((op1 == MOVE) && (i1->flags == LENL) &&
	    (sm1 == REG) && ISA(i1->src.areg) &&
	    (dm1 == REG) && ISD(dr1)) {

		ti2 = i2;
		while (!sets(ti2, dr1)) {

			if ((ti2->opcode == MOVE) && (ti2->flags == LENL) &&
			    (ti2->src.amode == REG) && ISD(ti2->src.areg) &&
			    (ti2->dst.amode == REG) && ISA(ti2->dst.areg) &&
			    (dr1 == ti2->src.areg)) {
	
				/*
				 * If the intermediate register isn't dead,
				 * then we have to keep using it.
				 */
				if ((ti2->live & RM(ti2->src.areg)) != 0)
					goto end14;
	
				i1->dst.areg = ti2->dst.areg;
	
			     	delinst(bp, ti2);
			    	DBG(printf("%d ", __LINE__))
			     	return TRUE;
			}

			if (ti2->next == NULL)
				goto end14;

			ti2 = ti2->next;
		}
	}
end14:

	/*
	 *	move.l	Dm, An		=>	move.l	Dm, Ao
	 *	lea	(An), Ao
	 *
	 *	where An is dead
	 */
	if ((op1 == MOVE) && (op2 == LEA) &&
	    (sm1 == REG) && ISD(i1->src.areg) &&
	    (dm1 == REG) && ISA(dr1) &&
	    (i2->src.amode == REGI) && (i2->dst.amode == REG) &&
	    ISA(i2->dst.areg) && (dr1 == i2->src.areg)) {

		if ((i2->live & RM(i2->src.areg)) == 0) {

			i1->dst.areg = i2->dst.areg;

			delinst(bp, i2);
		    	DBG(printf("%d ", __LINE__))
			return TRUE;
		}
	}

	/*
	 *	lea	X, An		=>	lea	X, Ao
	 *	lea	(An), Ao
	 *
	 *	where An is dead
	 */
	if ((op1 == LEA) && (op2 == LEA) &&
	    (i2->src.amode == REGI) && (dr1 == i2->src.areg)) {

		if ((i2->live & RM(i2->src.areg)) == 0) {

			i1->dst.areg = i2->dst.areg;

			delinst(bp, i2);
		    	DBG(printf("%d ", __LINE__))
			return TRUE;
		}
	}

	/*
	 *	lea	N(Am), Am	=>
	 *	?	(Am)[,...]		?	N(Am)[,...]
	 *
	 *	Where Am is either dead after the second instruction or
	 *	is a direct destination of the second instruction.
	 */
	if ((op1 == LEA) && (i1->src.amode == REGID) &&
	    (i1->src.areg == i1->dst.areg) &&
	    (i2->src.amode == REGI) && (i1->dst.areg == i2->src.areg)) {

		if (((i2->live & RM(i2->src.areg)) == 0) ||
		   ((i2->dst.amode == REG) && (i2->dst.areg == i2->src.areg))) {
			i2->src.amode = REGID;
			i2->src.disp = i1->src.disp;
			delinst(bp, i1);
		    	DBG(printf("%d ", __LINE__))
			return TRUE;
		}
	}

	/*
	 *	lea	N(Am), Am	=>
	 *	?	X, (Am)			?	X, N(Am)
	 *
	 *	Where X doesn't reference Am, and Am is dead after the
	 *	second instruction.
	 */
	if ((op1 == LEA) && (i1->src.amode == REGID) &&
	    (i1->src.areg == i1->dst.areg) &&
	    (i2->dst.amode == REGI) && (i1->dst.areg == i2->dst.areg)) {

		if (((i2->live & RM(i2->dst.areg)) == 0) &&
		    ((i2->src.amode == IMM) || (i2->src.amode == ABS) ||
		     (i2->src.areg != i2->dst.areg))) {
			i2->dst.amode = REGID;
			i2->dst.disp = i1->src.disp;
			delinst(bp, i1);
		    	DBG(printf("%d ", __LINE__))
			return TRUE;
		}
	}

	/*
	 *	lea	X, Am		=>	...deleted...
	 *	clr.x	(Am)			clr.x	X
	 *
	 *	where Am is dead
	 */
	if ((op1 == LEA) && (op2 == CLR) && i2->src.amode == REGI &&
	    (i1->dst.areg == i2->src.areg)) {

		if ((i2->live & RM(i2->src.areg)) == 0) {
			i2->src = i1->src;
	
			delinst(bp, i1);
		    	DBG(printf("%d ", __LINE__))
			return TRUE;
		}
	}

	/*
	 *	lea	X, Am		=>	...deleted...
	 *	move.x	Y, (Am)			move.x	Y, X
	 *
	 *	where Am is dead
	 */
	if ((op1 == LEA) && (op2 == MOVE) && i2->dst.amode == REGI &&
	    /* v123: indexed lea's stay when the value side is memory */
	    (M(i1->src.amode) != REGIDX ||
	     M(i2->src.amode) < REGI || M(i2->src.amode) > REGIDX) &&
	    (i1->dst.areg == i2->dst.areg)) {

		if ((i2->live & RM(i2->dst.areg)) == 0) {
			i2->dst = i1->src;

			delinst(bp, i1);
		    	DBG(printf("%d ", __LINE__))
			return TRUE;
		}
	}

	/*
	 *	lea	X, Am		=>	...deleted...
	 *	move.x	(Am), Y			move.x	X, Y
	 *
	 *	where Am is dead
	 */
	if ((op1 == LEA) && (op2 == MOVE) && i2->src.amode == REGI &&
	    /* v123: indexed lea's stay when the value side is memory */
	    (M(i1->src.amode) != REGIDX ||
	     M(i2->dst.amode) < REGI || M(i2->dst.amode) > REGIDX) &&
	    (i1->dst.areg == i2->src.areg)) {

		if ((i2->live & RM(i2->src.areg)) == 0) {
			i2->src = i1->src;

			delinst(bp, i1);
		    	DBG(printf("%d ", __LINE__))
			return TRUE;
		}
	}

	/*
	 *	move.x	Dm, X		=>	move.x	Dm, X
	 *	cmp.x	#N, X			cmp.x	#N, Dm
	 *
	 *	Where X isn't register direct.
	 *
	 *	Since X generally references memory, we can compare
	 *	with the register faster.
	 */
	if (	/* v123 reconstruction: v121 fuses this only for frame
		 * locals - stores to globals stay compared in memory */
	    (op1 == MOVE) && (op2 == CMP) &&
	    (i1->flags == i2->flags) && (i2->src.amode == IMM) &&
	    (sm1 == REG) && ISD(i1->src.areg) &&
	    (dm1 == REGID) && (dr1 == A6) &&
	    opeq(&i1->dst, &i2->dst) && ((dm1 & (INC|DEC)) == 0)) {

		/* v123 reconstruction: when the slot is tested AGAIN further
		 * on, v121 reloads it once and compares the register both
		 * times instead of fusing (maps_window_loop's object id) -
		 * insert the reload and leave both compares to the
		 * register-reuse rule above. */
		register INST	*ti = i2->next;
		int		limit = 8;
		int		again = FALSE;
		int		hopped = FALSE;

		while (limit-- > 0) {
			if (ti == NULL) {	/* the block ended at its
						 * branch - the second test
						 * lives in the fall-through */
				if (hopped || bp->last != i2 ||
				    bp->bfall == NULL)
					break;
				hopped = TRUE;
				ti = bp->bfall->first;
				continue;
			}
			if (ti->opcode == CMP && ti->flags == i1->flags &&
			    ti->src.amode == IMM &&
			    M(ti->dst.amode) == REGID &&
			    ti->dst.areg == A6 &&
			    ti->dst.disp == i1->dst.disp) {
				again = TRUE;
				break;
			}
			if (ti->opcode == JSR || ti->opcode == BSR ||
			    ti->opcode == JMP || ti->opcode == RTS ||
			    ti->opcode == UNLK ||
			    (ti->dst.amode == REG &&
			     ti->dst.areg == i1->src.areg) ||
			    (M(ti->dst.amode) >= REGI && M(ti->dst.amode) <= REGIDX &&
			     ti->dst.areg == A6 && ti->dst.disp == i1->dst.disp))
				break;
			ti = ti->next;
		}

		if (again) {
			register INST	*ni;

			ni = (INST *) alloc(sizeof(INST));
			ni->flags = i1->flags;
			ni->opcode = MOVE;
			ni->live = i1->live;
			ni->rref = ni->rset = 0;
			ni->src = dupop(&i1->dst);
			ni->dst.amode = REG;
			ni->dst.areg = i1->src.areg;
			ni->dst.ireg = 0;
			ni->dst.disp = 0;

			ni->next = i2;
			ni->prev = i1;
			i1->next = ni;
			i2->prev = ni;
			DBG(printf("%d ", __LINE__))
			return TRUE;
		}

		freeop(&i2->dst);
		i2->dst.amode = REG;
		i2->dst.areg = i1->src.areg;

	    	DBG(printf("%d ", __LINE__))
		return TRUE;
	}


	/*
	 * Try to use register indirect w/ displacement and/or index
	 */

	/* (feeds_addr() lives at file scope below) */

	/*
	 * v123 reconstruction: registerized word index -
	 *
	 *	ext.l	Dm			move.w	Dm, Dn
	 *	move.l	Dm, Dn		=>	asl.l	#k, Dn
	 *	asl.l	#k, Dn
	 *
	 * hcc extends a register variable in place before scaling a copy;
	 * the original works on the word and drops the ext (the register
	 * variable keeps its word value, later uses re-extend).  The asl
	 * then feeds the asl.w/ext.l swap and the indexed rewrite below.
	 */
	if ((op1 == EXT) && (i1->flags & LENL) &&
	    i1->src.amode == REG && ISD(i1->src.areg) &&
	    (op2 == MOVE) && (i2->flags == LENL) &&
	    i2->src.amode == REG && i2->src.areg == i1->src.areg &&
	    i2->dst.amode == REG && ISD(i2->dst.areg) &&
	    i2->dst.areg != i1->src.areg &&
	    i2->next != NULL && i2->next->opcode == ASL &&
	    (i2->next->flags & LENL) &&
	    i2->next->src.amode == IMM &&
	    i2->next->src.disp >= 1 && i2->next->src.disp <= 8 &&
	    i2->next->dst.amode == REG &&
	    i2->next->dst.areg == i2->dst.areg &&
	    feeds_addr(i2->next)) {

		{
			register INST	*i3 = i2->next;
			int	dm = i1->src.areg;
			int	dn = i2->dst.areg;
			long	k = i3->src.disp;

			i1->opcode = MOVE;	/* move.w Dm,Dn */
			i1->flags = LENW;
			i1->src.amode = REG;
			i1->src.areg = dm;
			i1->dst.amode = REG;
			i1->dst.areg = dn;

			i2->opcode = ASL;	/* asl.w #k,Dn */
			i2->flags = LENW;
			i2->src.amode = IMM;
			i2->src.disp = k;
			i2->dst.amode = REG;
			i2->dst.areg = dn;

			i3->opcode = EXT;	/* ext.l Dn */
			i3->flags = LENL;
			i3->src.amode = REG;
			i3->src.areg = dn;
			i3->dst.amode = NONE;
		}
	    	DBG(printf("%d ", __LINE__))
		return TRUE;
	}

	/*
	 * v123 reconstruction:
	 *
	 *	ext.l	Dn			asl.w	#k, Dn
	 *	asl.l	#k, Dn		=>	ext.l	Dn
	 *
	 * The original compiler scaled word indexes before extending (the
	 * word shift is faster); SIMCITY.PRG has asl.w #2/#3/#5 + ext.l
	 * on every shift that feeds address arithmetic (add.l #base
	 * follows) and keeps asl.l for value computations (e.g. a long
	 * scale factor stored to a local).  Valid while the shifted word
	 * cannot overflow 15 bits - true for every table index in this
	 * program, as the original build itself relied on.
	 */
	if ((op1 == EXT) && (i1->flags & LENL) &&
	    i1->src.amode == REG && ISD(i1->src.areg) &&
	    (op2 == ASL) && (i2->flags & LENL) &&
	    i2->src.amode == IMM && i2->src.disp >= 1 && i2->src.disp <= 8 &&
	    i2->dst.amode == REG && i2->dst.areg == i1->src.areg &&
	    feeds_addr(i2)) {

		i1->opcode = ASL;
		i1->flags = LENW;
		i1->dst.amode = REG;
		i1->dst.areg = i2->dst.areg;
		i1->src.amode = IMM;
		i1->src.disp = i2->src.disp;

		i2->opcode = EXT;
		i2->flags = LENL;
		i2->src.amode = REG;
		i2->src.areg = i1->dst.areg;
		i2->dst.amode = 0;
		DBG(printf("%d ", __LINE__))
		return TRUE;
	}

	/*
	 * v123 reconstruction: the unsigned twin of the asl.w/ext.l swap -
	 *
	 *	moveq	#0, Dn			move.w	S, Dn
	 *	move.w	S, Dn			lsl.w	#k, Dn
	 *	lsl.l	#k, Dn		=>	moveq	#0, Dm
	 *	add.l	X, Dn			move.w	Dn, Dm
	 *	movea.l	Dn, Am			add.l	X, Dm
	 *					movea.l	Dm, Am
	 *
	 * An unsigned word index is scaled in 16 bits and only then widened,
	 * and the widened value goes into the NEXT temporary (Dm = Dn+1);
	 * hcc widens first and shifts long.  SIMCITY.PRG has 13 lsl.w and a
	 * single lsl.l, so the narrow form is what it always used.
	 *
	 * Confined to the address computation this appears in - the run that
	 * ends in movea.l, where Dn dies - so no renaming beyond those two
	 * instructions is needed, and Dm has to be free across it.
	 */
	if ((op1 == MOVEQ || (op1 == MOVE && (i1->flags & LENL))) &&
	    i1->src.amode == IMM && i1->src.disp == 0 &&
	    i1->dst.amode == REG && ISD(i1->dst.areg) &&
	    op2 == MOVE && (i2->flags & LENW) &&
	    i2->dst.amode == REG && i2->dst.areg == i1->dst.areg &&
	    i2->next != NULL) {
		register int	dn = i1->dst.areg;
		int		dm = dn + 1;
		register INST	*i3 = i2->next;

		if (ISD(dm) && i3->opcode == LSL && (i3->flags & LENL) &&
		    i3->src.amode == IMM &&
		    i3->src.disp >= 1 && i3->src.disp <= 8 &&
		    i3->dst.amode == REG && i3->dst.areg == dn &&
		    i3->next != NULL && i3->next->next != NULL) {
			register INST	*i4 = i3->next;
			register INST	*i5 = i4->next;

			if (i4->opcode == ADD && (i4->flags & LENL) &&
			    i4->dst.amode == REG && i4->dst.areg == dn &&
			    i5->opcode == MOVE && (i5->flags & LENL) &&
			    i5->src.amode == REG && i5->src.areg == dn &&
			    i5->dst.amode == REG && ISA(i5->dst.areg) &&
			    (i5->live & (RM(dn) | RM(dm))) == 0 &&
			    (i1->live & RM(dm)) == 0 &&
			    !opnd_refs(&i2->src, dm) &&
			    !opnd_refs(&i4->src, dm)) {
				register INST	*ni;
				int	k = i3->src.disp;

				i1->opcode = MOVE;	/* move.w S, Dn */
				i1->flags = LENW;
				i1->src = i2->src;
				i1->dst.amode = REG;
				i1->dst.areg = dn;
				i1->dst.disp = 0;

				i2->opcode = LSL;	/* lsl.w #k, Dn */
				i2->flags = LENW;
				i2->src.amode = IMM;
				i2->src.disp = k;
				i2->src.areg = 0;
				i2->src.ireg = 0;
				i2->dst.amode = REG;
				i2->dst.areg = dn;
				i2->dst.disp = 0;

				i3->opcode = MOVEQ;	/* moveq #0, Dm */
				i3->flags = LENL;
				i3->src.amode = IMM;
				i3->src.disp = 0;
				i3->src.areg = 0;
				i3->src.ireg = 0;
				i3->dst.amode = REG;
				i3->dst.areg = dm;
				i3->dst.disp = 0;

				ni = (INST *) malloc(sizeof(INST));
				*ni = *i3;		/* move.w Dn, Dm */
				ni->opcode = MOVE;
				ni->flags = LENW;
				ni->src.amode = REG;
				ni->src.areg = dn;
				ni->src.disp = 0;
				ni->dst.amode = REG;
				ni->dst.areg = dm;
				ni->dst.disp = 0;
				ni->prev = i3;
				ni->next = i4;
				i3->next = ni;
				i4->prev = ni;

				i4->dst.areg = dm;	/* the tail works in Dm */
				i5->src.areg = dm;

				DBG(printf("%d ", __LINE__))
				return TRUE;
			}
		}
	}

	/*
	 * v123 reconstruction: a word index used straight in an EA needs no
	 * extension -
	 *
	 *	ext.l	Dn			...deleted...
	 *	???	0(Am,Dn.l)	=>	???	0(Am,Dn.w)
	 */
	if ((op1 == EXT) && (i1->flags & LENL) &&
	    i1->src.amode == REG && ISD(i1->src.areg)) {
		struct opnd *uop = NULL;

		if (i2->src.amode == (REGIDX|XLONG) &&
		    i2->src.ireg == i1->src.areg)
			uop = &i2->src;
		else if (i2->dst.amode == (REGIDX|XLONG) &&
		    i2->dst.ireg == i1->src.areg)
			uop = &i2->dst;

		if (uop != NULL &&
		    !(i2->next != NULL &&
		      (reg_ref(i2->next) & RM(i1->src.areg)))) {
			uop->amode = REGIDX;
			delinst(bp, i1);
			DBG(printf("%d ", __LINE__))
			return TRUE;
		}
	}

	/*
	 * v123 reconstruction: the two-dimensional variant, where the row
	 * base lands in Am first and the scaled column index is added to it -
	 *
	 *	ext.l	Dn			...deleted...
	 *	 ...  (base -> Am)		 ...  (unchanged)
	 *	add.l	Dn, Am		=>	...deleted...
	 *	???	(Am)			???	0(Am,Dn.w)
	 *
	 * The ext.l is what proves a word index is enough, exactly as in the
	 * constant-base rewrite below; it need not be adjacent, since the row
	 * base is computed in between.  Both registers must be dead after the
	 * reference, so nothing can observe the address we no longer form.
	 */
	if ((op1 == ADD) && (i1->flags & LENL) &&
	    (sm1 == REG) && ISD(i1->src.areg) &&
	    (dm1 == REG) && ISA(dr1) &&
	    (M(i2->src.amode) == REGI || M(i2->dst.amode) == REGI)) {

		register INST	*pv;
		int	dn = i1->src.areg;
		int	is_src = (M(i2->src.amode) == REGI &&
				  i2->src.areg == dr1 &&
				  (i2->src.amode & (INC|DEC)) == 0);
		int	is_dst = (M(i2->dst.amode) == REGI &&
				  i2->dst.areg == dr1 &&
				  (i2->dst.amode & (INC|DEC)) == 0);

		/* walk back to the ext.l that widened Dn, refusing if anything
		 * in between writes it (the value would no longer be that
		 * sign-extended word) */
		for (pv = i1->prev; pv != NULL; pv = pv->prev) {
			if (pv->opcode == EXT && (pv->flags & LENL) &&
			    pv->src.amode == REG && pv->src.areg == dn)
				break;
			if (pv->dst.amode == REG && pv->dst.areg == dn)
				{ pv = NULL; break; }
			if (pv->opcode == JSR || pv->opcode == BSR)
				{ pv = NULL; break; }
		}

		if (pv != NULL && (is_src != is_dst) &&
		    (i2->live & RM(dr1)) == 0 && (i2->live & RM(dn)) == 0) {

			struct opnd *op = is_src ? &i2->src : &i2->dst;

			op->amode = REGIDX | (op->amode & (SYMB|INC|DEC));
			op->areg = dr1;
			op->ireg = dn;
			op->disp = 0;

			delinst(bp, pv);
			delinst(bp, i1);
			DBG(printf("%d ", __LINE__))
			return TRUE;
		}
	}

	/*
	 * v123 reconstruction: a CONSTANT offset off a pointer already in an
	 * address register becomes a displacement -
	 *
	 *	move.l	An, Dn
	 *	add.l	#k, Dn		=>	???	k(An)
	 *	movea.l	Dn, Am
	 *	???	(Am)
	 *
	 * "tbl[7] = 0" with tbl in a3 is "clr.w 14(a3)" in SIMCITY.PRG; hcc
	 * builds the address instead.  The chain this replaces appears ZERO
	 * times in the original - it always folds - so there is no case to
	 * exclude.  Dn and Am must both be dead after the access.
	 */
	if (op1 == MOVE && (i1->flags & LENL) &&
	    sm1 == REG && ISA(i1->src.areg) &&
	    dm1 == REG && ISD(dr1) &&
	    op2 == ADD && (i2->flags & LENL) &&
	    i2->src.amode == IMM && DOK(i2->src.disp) &&
	    i2->dst.amode == REG && i2->dst.areg == dr1 &&
	    i2->next != NULL && i2->next->opcode == MOVE &&
	    (i2->next->flags & LENL) &&
	    i2->next->src.amode == REG && i2->next->src.areg == dr1 &&
	    i2->next->dst.amode == REG && ISA(i2->next->dst.areg) &&
	    i2->next->next != NULL) {
		register INST	*i3 = i2->next;
		register INST	*i4 = i3->next;
		int		am = i3->dst.areg;
		int		an = i1->src.areg;
		long		k = i2->src.disp;
		struct opnd	*uop = NULL;

		if (i4->src.amode == REGI && i4->src.areg == am)
			uop = &i4->src;
		else if (i4->dst.amode == REGI && i4->dst.areg == am)
			uop = &i4->dst;
		/* the other operand must not also go through Am */
		if (uop == &i4->src && M(i4->dst.amode) >= REGI &&
		    M(i4->dst.amode) <= REGIDX && i4->dst.areg == am)
			uop = NULL;
		if (uop == &i4->dst && M(i4->src.amode) >= REGI &&
		    M(i4->src.amode) <= REGIDX && i4->src.areg == am)
			uop = NULL;

		/* Am must be dead - the address is not reused - but Dn need not
		 * be.  hcc uses d0 as its universal scratch and the liveness at
		 * a branch is conservative: eval_problems shows d0 "live" after
		 * the chain when the very next thing at the branch target
		 * rewrites it.  The chain exists only to build this address.
		 * Restricted to d0 so the relaxation cannot touch a register
		 * variable, where a live-out value would be real. */
		if (uop != NULL && (i4->live & RM(am)) == 0 && an != am &&
		    dr1 == D0) {
			uop->amode = REGID;
			uop->areg = an;
			uop->disp = k;
			delinst(bp, i3);
			delinst(bp, i2);
			delinst(bp, i1);
			DBG(printf("%d ", __LINE__))
			return TRUE;
		}
	}

	/*
	 * v123 reconstruction: a constant-base address materialized INTO a
	 * register variable is built with an indexed lea through a scratch
	 * address register, not by adding the base into the index -
	 *
	 *	ext.l	Dn			movea.l	#base, A0
	 *	add.l	#base, Dn	=>	lea	0(A0,Dn.w), Ak
	 *	movea.l	Dn, Ak
	 *
	 * Only for a 16-byte element (asl.w #4).  do_tool's tool table is the
	 * one compiled site in SIMCITY.PRG that does this; the seven
	 * constant-base chains that also run into a register variable are all
	 * other scales - five asl.w #5 (the window table), one asl.w #3 and
	 * one muls - and not one of them folds.
	 */
	if (op1 == ADD && (i1->flags & LENL) &&
	    (sm1 == IMM || sm1 == (IMM|SYMB)) &&
	    dm1 == REG && ISD(dr1) &&
	    op2 == MOVE && (i2->flags & LENL) &&
	    i2->src.amode == REG && i2->src.areg == dr1 &&
	    i2->dst.amode == REG && ISA(i2->dst.areg) &&
	    i2->dst.areg >= A3 && i2->dst.areg <= A5 &&
	    (i2->live & RM(A0)) == 0 &&
	    i1->prev != NULL && i1->prev->opcode == EXT &&
	    (i1->prev->flags & LENL) &&
	    i1->prev->src.amode == REG && i1->prev->src.areg == dr1 &&
	    i1->prev->prev != NULL && i1->prev->prev->opcode == ASL &&
	    (i1->prev->prev->flags & LENW) &&
	    i1->prev->prev->src.amode == IMM &&
	    i1->prev->prev->src.disp == 4 &&
	    i1->prev->prev->dst.amode == REG &&
	    i1->prev->prev->dst.areg == dr1) {
		register INST	*pv = i1->prev;
		int		ak = i2->dst.areg;

		i1->opcode = MOVE;		/* movea.l #base, A0 */
		i1->flags = LENL;
		i1->dst.amode = REG;
		i1->dst.areg = A0;

		freeop(&i2->src);		/* lea 0(A0,Dn.w), Ak */
		i2->opcode = LEA;
		i2->flags = 0;
		i2->src.amode = REGIDX;
		i2->src.areg = A0;
		i2->src.ireg = dr1;
		i2->src.disp = 0;
		i2->dst.amode = REG;
		i2->dst.areg = ak;

		delinst(bp, pv);
		DBG(printf("%d ", __LINE__))
		return TRUE;
	}

	/*
	 * v123 reconstruction (the Nisimura/Lepore rewrite): hcc computes a
	 * constant-base array reference arithmetically -
	 *
	 *	[ext.l	Dn]			...deleted...
	 *	add.l	#base, Dn		...deleted...
	 *	move.l	Dn, Am		=>	move.l	#base, Am
	 *	???	N(Am) or (Am)		???	N(Am,Dn.w)
	 *
	 * The base may also be a memory long - add.l (Ax),Dn (the
	 * map_col_ptrs column-pointer idiom) becomes move.l (Ax),Am.
	 *
	 * SIMCITY.PRG uses the indexed form throughout (261 sites).  The
	 * word index is exactly what the deleted ext.l proved; both Am and
	 * Dn must be dead after the reference.
	 */
	if ((op1 == ADD) && (i1->flags & LENL) &&
	    (sm1 == IMM || sm1 == (IMM|SYMB) ||
	     sm1 == REGI || sm1 == REGID ||
	     (sm1 == REG && ISA(i1->src.areg))) &&
	    (dm1 == REG) && ISD(dr1) &&
	    (op2 == MOVE) && (i2->flags & LENL) &&
	    (i2->src.amode == REG) && (i2->src.areg == dr1) &&
	    (i2->dst.amode == REG) && ISA(i2->dst.areg)) {

		register INST *pv = i1->prev;
		register INST *i3 = i2->next;
		int am = i2->dst.areg;
		register INST *sh;
		int	bigscale = 0;
		int	limit;

		/* A 32-BYTE ELEMENT never folds.  Counting the constant-base
		 * sites in SIMCITY.PRG by the shift that produced the index:
		 *
		 *	asl.w #2   12 folded / 128 not
		 *	add.w Dn   78 / 90
		 *	asl.w #4    3 / 1
		 *	asl.w #5    0 / 10      <- never
		 *
		 * The ten are the g_window_table accessors - win_get, win_set,
		 * delete_window, redraw_all_windows, create_window - which is
		 * why they were the worst-scoring group left in window.c. */
		limit = 6;			/* the shift that made THIS index is close by */
		for (sh = pv; sh != NULL && limit-- > 0; sh = sh->prev) {
			if (sh->opcode == ASL && (sh->flags & LENW) &&
			    sh->src.amode == IMM &&
			    sh->dst.amode == REG && sh->dst.areg == dr1) {
				bigscale = (sh->src.disp >= 5);
				break;
			}
			if (sh->dst.amode == REG && sh->dst.areg == dr1)
				break;			/* something else made the index */
		}
		if (bigscale)
			goto not_constbase;

		/* the old (extended) index value is gone after i3 either
		 * when Dn is dead or when i3 itself overwrites Dn */
		if (i3 != NULL &&
		    /* a LONG element loaded into a frame slot keeps its chain:
		     * redraw_window reads a 4-byte tree pointer out of the
		     * window table and the original computes the address
		     * rather than folding it into an indexed EA */
		    !(i3->opcode == MOVE && (i3->flags & LENL) &&
		      M(i3->dst.amode) == REGID && i3->dst.areg == A6 &&
		      (M(i3->src.amode) == REGI || M(i3->src.amode) == REGID) &&
		      i3->src.areg == am) &&
		    pv != NULL && pv->opcode == EXT && (pv->flags & LENL) &&
		    pv->src.amode == REG && pv->src.areg == dr1 &&
		    /* muls-scaled indexes fold too when the element move is
		     * a plain load or store through (Am); a muls feeding
		     * further arithmetic keeps its chain */
		    !(pv->prev != NULL && pv->prev->opcode == MULS &&
		      !(i3->opcode == MOVE &&
		        (M(i3->src.amode) == REGI || M(i3->dst.amode) == REGI))) &&
		    ((i3->live & RM(am)) == 0 ||
		     (sm1 == REG && i3->dst.amode == REG &&
		      i3->dst.areg == am)) &&
		    /* register-base folds also allow i3 overwriting Dn
		     * (EA reads precede writes); constant-base rewrites
		     * keep v121's stricter dead-index requirement */
		    ((i3->live & RM(dr1)) == 0 && sm1 != REG ?
		     !(i3->dst.amode == REG && i3->dst.areg == dr1) : 1) &&
		    ((i3->live & RM(dr1)) == 0 ||
		     (sm1 == REG && i3->dst.amode == REG &&
		      i3->dst.areg == dr1 &&
		      /* ...only when the index came from a register HCC
		       * ITSELF allocated.  A `register short' is left in the
		       * frame by hcc and hoisted here by reg.c, and v121
		       * keeps the arithmetic chain for those - which is the
		       * whole difference between eval_problems (short j,
		       * hcc emits `move.w -2(a6),d0') and send_messages
		       * (int j, hcc emits `ext.l d3 / move.l d3,d0'), two
		       * sites that are otherwise instruction-identical. */
		      pv->prev != NULL && pv->prev->prev != NULL &&
		      pv->prev->prev->opcode == MOVE &&
		      pv->prev->prev->src.amode == REG &&
		      ISD(pv->prev->prev->src.areg) &&
		      pv->prev->prev->dst.amode == REG &&
		      pv->prev->prev->dst.areg == dr1 &&
		      (omask & RM(pv->prev->prev->src.areg))) ||
		     /* a store or test through Am only reads the index - the
		      * original rewrites it even when d0 stays formally live
		      * (the return-value convention at rts), but only in
		      * functions that kept their frame (frameless do_rail /
		      * do_rad_tile keep the arithmetic chain), and only for
		      * the word-element idiom whose index was doubled with
		      * add.w (wider scales - delete_window's *32 - keep it) */
		     /* A CONSTANT base folds even in a frameless function whose
		      * last statement leaves d0 formally live at rts - push_pos,
		      * do_fire, traffic_scan.  A base read from MEMORY does not:
		      * that is the map_col_ptrs[x][y] chain, and do_rail keeps
		      * it. */
		     (((sm1 == IMM || sm1 == (IMM|SYMB)) || f_framed ||
		       /* a register-sourced index folds even without a frame
			* (eval_problems); a memory-loaded one in a frameless
			* function keeps its chain (do_rail) */
		       (pv->prev != NULL && pv->prev->prev != NULL &&
		        pv->prev->prev->opcode == MOVE &&
		        pv->prev->prev->src.amode == REG &&
		        ISD(pv->prev->prev->src.areg) &&
		        pv->prev->prev->dst.amode == REG &&
		        pv->prev->prev->dst.areg == dr1) ||
		       /* ...and a STORE folds in a frameless function with a
		        * memory-loaded index too, so long as the function has
		        * register variables at all.  do_rail has NONE - no
		        * movem, nothing promoted - and its two stores are the
		        * only memory-base indexed stores in SIMCITY.PRG that
		        * keep the chain; do_fire's byte-for-byte identical
		        * sequence folds, as do the other 33. */
		       (nmask != 0 &&
		        (M(i3->dst.amode) == REGI ||
		         M(i3->dst.amode) == REGID) &&
		        (i3->dst.amode & (INC|DEC)) == 0 &&
		        i3->dst.areg == am)) &&
		      pv->prev != NULL && pv->prev->opcode == ADD &&
		      (pv->prev->flags & LENW) &&
		      pv->prev->src.amode == REG && pv->prev->src.areg == dr1 &&
		      pv->prev->dst.amode == REG && pv->prev->dst.areg == dr1 &&
		      (((i3->opcode == MOVE ||
		         /* a read-modify-write through the element folds too:
		          * 13 sites in SIMCITY.PRG (cmpi/ori/addq/addi/subi/
		          * add), and not one keeps the arithmetic chain. */
		         i3->opcode == ADD || i3->opcode == SUB ||
		         i3->opcode == ADDQ || i3->opcode == SUBQ ||
		         i3->opcode == AND || i3->opcode == OR ||
		         i3->opcode == EOR || i3->opcode == CMP) &&
		        (((M(i3->dst.amode) == REGI || M(i3->dst.amode) == REGID) &&
		          (i3->dst.amode & (INC|DEC)) == 0 &&
		          i3->dst.areg == am) ||
		         /* a load into a frame slot folds too (trees_smooth's
		          * edge lookup); a load into a register or a global
		          * keeps its chain.  A LONG element keeps it as well -
		          * redraw_window reads a 4-byte tree pointer out of the
		          * window table into a frame slot and the original
		          * computes the address rather than folding it */
		         (i3->opcode == MOVE &&
		          M(i3->src.amode) == REGI && i3->src.areg == am &&
		          !(i3->flags & LENL) &&
		          ((M(i3->dst.amode) == REGID && i3->dst.areg == A6) ||
		           /* ...or straight into a global: pull_pos reads
		            * g_traffic_stack_x[sp] into sim_x and the original
		            * folds it - but NOT when the load is the last thing
		            * the function does before its rts, which is where
		            * init_scenario and do_sim_init keep their chains.
		            * (A STORE through the index folds even there:
		            * push_pos.)  An interior block boundary is fine -
		            * do_train_sprite and move_objects fold at one. */
		           (M(i3->dst.amode) == ABS &&
		            !nextisret(bp, i3)))))) ||
		       ((i3->opcode == TST || i3->opcode == CMP) &&
		        (M(i3->src.amode) == REGI || M(i3->src.amode) == REGID) &&
		        (i3->src.amode & (INC|DEC)) == 0 &&
		        i3->src.areg == am) ||
		       /* a plain indexed load into a REGISTER VARIABLE folds
		        * (4 sites in SIMCITY.PRG, none keep the chain); the
		        * same load into scratch d0 keeps it (40 sites) unless
		        * it is the return value handed straight to the
		        * epilogue - get_sprite_dir, and no site with the
		        * chain sits there. */
		       (i3->opcode == MOVE &&
		        M(i3->src.amode) == REGI && i3->src.areg == am &&
		        (i3->src.amode & (INC|DEC)) == 0 &&
		        i3->dst.amode == REG && ISD(i3->dst.areg) &&
		        (i3->dst.areg >= D0 + 3 || atepilogue(bp, i3))) ||
		       /* ...or the ADDRESS itself pushed as a call argument */
		       (i3->opcode == MOVE && (i3->flags & LENL) &&
		        i3->src.amode == REG && i3->src.areg == am &&
		        i3->dst.amode == (REGI|DEC) && i3->dst.areg == SP)))) ||
		     /* A MULS-SCALED index (a struct array: obj_draw_tree's
		      * 24-byte OBJECT) folds only when the element is read at
		      * offset 0 into a register variable - 5 sites, all of that
		      * shape.  Every muls-scaled access at a NONZERO offset
		      * keeps the chain (4 sites), which is why the two forms
		      * sit side by side in obj_draw_tree. */
		     (pv->prev != NULL && pv->prev->opcode == MULS &&
		      i3->opcode == MOVE &&
		      M(i3->src.amode) == REGI && i3->src.areg == am &&
		      (i3->src.amode & (INC|DEC)) == 0 &&
		      i3->dst.amode == REG && ISD(i3->dst.areg) &&
		      i3->dst.areg >= D0 + 3)) {

			struct opnd *uop = NULL;

			/* The address pushed straight as a call argument
			 * becomes `pea 0(An,Dn.w)'.  SIMCITY.PRG has three
			 * such pea's (two of them split_path's) and not one
			 * push of an address the arithmetic chain built. */
			if (i3->opcode == MOVE && (i3->flags & LENL) &&
			    i3->src.amode == REG && i3->src.areg == am &&
			    i3->dst.amode == (REGI|DEC) && i3->dst.areg == SP &&
			    (i3->live & RM(am)) == 0) {
				freeop(&i3->src);
				i3->opcode = PEA;
				i3->flags = 0;
				i3->src.amode = REGIDX;
				i3->src.disp = 0;
				i3->src.ireg = dr1;
				i3->dst.amode = NONE;
				if (sm1 == REG) {
					i3->src.areg = i1->src.areg;
					delinst(bp, i2);
				} else {
					i3->src.areg = am;
					i2->src = i1->src;
					i2->live |= RM(dr1);
					i1->src.amode = REG;
					i1->src.areg = 0;
				}
				delinst(bp, i1);
				delinst(bp, pv);
				DBG(printf("%d ", __LINE__))
				return TRUE;
			}

			/* "lea (Am),Ak" is not an element access - it is hcc
			 * copying the address it just built into the register
			 * variable that holds it.  Folding the index into it
			 * turns "add.l #base,d0 / movea.l d0,Ak" into
			 * "movea.l #base,Am / lea 0(Am,d0.w),Ak", and for an
			 * ABSOLUTE base that is not what the original does:
			 * across SIMCITY.PRG the arithmetic chain appears 245
			 * times against 2 for the indexed form (one of those
			 * in hand-written asm).  Leave it for the lea-copy
			 * collapse below. */
			if (i3->opcode == LEA && i3->src.amode == REGI &&
			    i3->src.areg == am)
				uop = NULL;
			else if (i3->src.amode == REGI && i3->src.areg == am)
				uop = &i3->src;
			else if (i3->src.amode == REGID && i3->src.areg == am &&
			    D8OK(i3->src.disp))
				uop = &i3->src;
			else if (i3->dst.amode == REGI && i3->dst.areg == am)
				uop = &i3->dst;
			else if (i3->dst.amode == REGID && i3->dst.areg == am &&
			    D8OK(i3->dst.disp))
				uop = &i3->dst;

			/* the other operand must not also reference Am */
			if (uop == &i3->src &&
			    (i3->dst.amode & MMASK) >= REGI &&
			    (i3->dst.amode & MMASK) <= REGIDX &&
			    i3->dst.areg == am)
				uop = NULL;
			if (uop == &i3->dst &&
			    (i3->src.amode & MMASK) >= REGI &&
			    (i3->src.amode & MMASK) <= REGIDX &&
			    i3->src.areg == am)
				uop = NULL;

			/* register base: only plain reg/immediate other
			 * operands (v121 keeps the chain when the element
			 * feeds arithmetic on the index register itself or
			 * pairs with another memory operand) */
			if (uop != NULL && sm1 == REG) {
				struct opnd *oth =
				    (uop == &i3->src) ? &i3->dst : &i3->src;
				if ((M(oth->amode) >= REGI &&
				     M(oth->amode) <= REGIDX) ||
				    (oth->amode == REG && ISD(oth->areg) &&
				     oth->areg == dr1 && i3->opcode != MOVE))
					uop = NULL;
			}

			if (uop != NULL && sm1 == REG) {
				/* base already in a register: use it as
				 * the index base and drop all three
				 * address-computation instructions */
				if (uop->amode == REGI)
					uop->disp = 0;
				uop->amode = REGIDX;
				uop->areg = i1->src.areg;
				uop->ireg = dr1;

				delinst(bp, i2);
				delinst(bp, i1);
				delinst(bp, pv);
				DBG(printf("%d ", __LINE__))
				return TRUE;
			}

			if (uop != NULL) {
				if (uop->amode == REGI)
					uop->disp = 0;
				uop->amode = REGIDX;
				uop->ireg = dr1;

				i2->src = i1->src;	/* move.l #base, Am */
				i2->live |= RM(dr1);

				/* ownership of any symbol string moved to
				 * i2; keep delinst from freeing it */
				i1->src.amode = REG;
				i1->src.areg = 0;

				delinst(bp, i1);
				delinst(bp, pv);
				DBG(printf("%d ", __LINE__))
				return TRUE;
			}

		}

		/* v123: when the element move pairs two memory operands,
		 * hcc used indexed lea's for the addresses -
		 * ext.l Dn / add.l Am,Dn / move.l Dn,Ak
		 *				=> lea 0(Am,Dn.w),Ak */
		if (pv != NULL && pv->opcode == EXT && (pv->flags & LENL) &&
		    pv->src.amode == REG && pv->src.areg == dr1 &&
		    !(pv->prev != NULL && pv->prev->opcode == MULS)) {
			if (sm1 == REG) {
				register INST *fu;
				for (fu = i2->next; fu != NULL ;fu = fu->next) {
					if (uses(fu, i2->dst.areg))
						break;
				}
				if (fu != NULL && fu->opcode == MOVE &&
				    M(fu->src.amode) >= REGI &&
				    M(fu->src.amode) <= REGIDX &&
				    M(fu->dst.amode) >= REGI &&
				    M(fu->dst.amode) <= REGIDX) {
					i2->opcode = LEA;
					i2->flags = 0;
					i2->src.amode = REGIDX;
					i2->src.disp = 0;
					i2->src.areg = i1->src.areg;
					i2->src.ireg = dr1;
					delinst(bp, i1);
					delinst(bp, pv);
					DBG(printf("%d ", __LINE__))
					return TRUE;
				}
			}
		}
	}
not_constbase:

	/*
	 * v123 reconstruction: v121 treats a muls.w result as an int and
	 * re-extends it before long address arithmetic -
	 *
	 *	muls.w	#k, Dn			muls.w	#k, Dn
	 *	add.l	#base, Dn	=>	ext.l	Dn
	 *					add.l	#base, Dn
	 */
	if ((op1 == MULS) &&
	    (op2 == ADD) && (i2->flags & LENL) &&
	    (i2->src.amode == IMM || i2->src.amode == (IMM|SYMB) ||
	     M(i2->src.amode) == REGID || M(i2->src.amode) == REGI ||
	     (i2->src.amode == REG && ISA(i2->src.areg))) &&
	    (i2->dst.amode == REG) && ISD(i2->dst.areg) &&
	    (dm1 == REG) && (dr1 == i2->dst.areg)) {

		register INST	*ni;

		ni = (INST *) alloc(sizeof(INST));
		ni->flags = LENL;
		ni->opcode = EXT;
		ni->live = i1->live;
		ni->rref = ni->rset = 0;
		ni->src.amode = REG;
		ni->src.areg = dr1;
		ni->src.ireg = 0;
		ni->src.disp = 0;
		ni->dst.amode = NONE;
		ni->dst.areg = 0;
		ni->dst.ireg = 0;
		ni->dst.disp = 0;
		ni->next = i2;
		ni->prev = i1;
		i1->next = ni;
		i2->prev = ni;

		DBG(printf("%d ", __LINE__))
		return TRUE;
	}


	/*
	 *	add.l	Am, Dn		=>	lea	0(Am,Dn.l), Ao
	 *	move.l	Dn, Ao
	 *
	 *	where Dn is dead
	 */
	if (FALSE &&	/* v123 reconstruction: v121 never fused this -
			 * SIMCITY.PRG keeps add.l Am,Dn + movea.l Dn,Ao */
	    (op1 == ADD) && (op2 == MOVE) &&
	    (sm1 == REG) && ISA(i1->src.areg) &&
	    (dm1 == REG) && ISD(dr1) &&
	    (i2->src.amode == REG) && ISD(i2->src.areg) &&
	    (i2->dst.amode == REG) && ISA(i2->dst.areg) &&
	    (dr1 == i2->src.areg) &&
	    (i1->flags & LENL) && (i2->flags & LENL)) {

		if ((i2->live & RM(i2->src.areg)) == 0) {

			i2->opcode = LEA;
			i2->flags = 0;

			i2->src.amode = REGIDX|XLONG;
			i2->src.disp = 0;
			i2->src.areg = i1->src.areg;
			i2->src.ireg = dr1;

		    	delinst(bp, i1);
		    	DBG(printf("%d ", __LINE__))
		    	return TRUE;
		}
	}

	/*
	 *	add.l	Dm, An		=>	move.x	0(An,Dm.l), Do
	 *	move.x	(An), Do
	 *
	 *	where An is dead
	 */
	if ((op1 == ADD) && (op2 == MOVE) &&
	    (sm1 == REG) && ISD(i1->src.areg) &&
	    (dm1 == REG) && ISA(dr1) &&
	    (i2->src.amode == REGI)&& ISA(i2->src.areg) &&
	    (i2->dst.amode == REG) && ISD(i2->dst.areg) &&
	    (dr1 == i2->src.areg) && (i1->flags & LENL)) {

		if ((i2->live & RM(i2->src.areg)) == 0) {

			i2->src.amode = REGIDX|XLONG;
			i2->src.disp = 0;
			i2->src.ireg = i1->src.areg;

		    	delinst(bp, i1);
		    	DBG(printf("%d ", __LINE__))
		    	return TRUE;
		}
	}

	/*
	 *	lea	N(Am), An	=>	lea	N(Am,Do.l), An
	 *	add.l	Do, An
	 *
	 */
	if ((op1 == LEA) && (op2 == ADD) &&
	    (sm1 == REGID) &&
	    /* v123 reconstruction: a frame array indexed by a genuine
	     * long (no ext.l ahead of it - save_city's register long)
	     * stays lea + adda; a word index (ext.l-widened, gem_init's
	     * loop counter) goes on to the frame-indexed form below */
	    !(i1->src.areg == A6 && !widened(i1, i2->src.areg)) &&
	    (i2->src.amode == REG) && ISD(i2->src.areg) &&
	    (i2->dst.amode == REG) && ISA(i2->dst.areg) &&
	    (dr1 == i2->dst.areg) && D8OK(i1->src.disp)) {

		i1->src.amode = REGIDX|XLONG;
		i1->src.ireg = i2->src.areg;
		delinst(bp, i2);
	    	DBG(printf("%d ", __LINE__))
		return TRUE;
	}



	/*
	 * v123 reconstruction: the frame-array variant of the indexed
	 * rewrite -
	 *
	 *	ext.l	Dn			...deleted...
	 *	lea	X(a6), Am		lea	X(a6), Am
	 *	adda.l	Dn, Am		=>	...deleted...
	 *	???	(Am)			???	0(Am,Dn.w)
	 *
	 * (alert[n] = c and friends).  Same liveness rules as the
	 * constant-base form above.
	 */
	if ((op1 == LEA) && (sm1 == REGID) && (i1->src.areg == A6) &&
	    (dm1 == REG) && ISA(dr1) &&
	    (op2 == ADD) && (i2->flags & LENL) &&
	    (i2->src.amode == REG) && ISD(i2->src.areg) &&
	    (i2->dst.amode == REG) && (i2->dst.areg == dr1)) {

		register INST *pv = i1->prev;
		register INST *i3 = i2->next;
		int dn = i2->src.areg;

		if (i3 != NULL &&
		    pv != NULL && pv->opcode == EXT && (pv->flags & LENL) &&
		    pv->src.amode == REG && pv->src.areg == dn &&
		    (i3->live & RM(dr1)) == 0 &&
		    (i3->live & RM(dn)) == 0 &&
		    !(i3->dst.amode == REG && i3->dst.areg == dn)) {

			struct opnd *uop = NULL;

			if (i3->src.amode == REGI && i3->src.areg == dr1)
				uop = &i3->src;
			else if (i3->dst.amode == REGI && i3->dst.areg == dr1)
				uop = &i3->dst;

			if (uop == &i3->src &&
			    (i3->dst.amode & MMASK) >= REGI &&
			    (i3->dst.amode & MMASK) <= REGIDX &&
			    i3->dst.areg == dr1)
				uop = NULL;
			if (uop == &i3->dst &&
			    (i3->src.amode & MMASK) >= REGI &&
			    (i3->src.amode & MMASK) <= REGIDX &&
			    i3->src.areg == dr1)
				uop = NULL;

			if (uop != NULL) {
				uop->amode = REGIDX;
				uop->ireg = dn;
				uop->disp = 0;
				delinst(bp, i2);
				delinst(bp, pv);
				DBG(printf("%d ", __LINE__))
				return TRUE;
			}
		}
	}

	/*
	 * Try to use the pre-decrement and post-increment modes
	 * whenever possible.
	 */

	/*
	 *	sub.l	#1, Am
	 *	... stuff ...
	 *	???.b	..(Am)..	=>	???.b	..-(Am)..
	 *
	 *	Nothing in "stuff" can refer to Am.
	 */
	if ((op1 == SUB) && (i1->flags & LENL) &&
	    (sm1 == IMM) && (i1->src.disp == 1) &&
	    (dm1 == REG) && ISA(dr1)) {

		while (i2 != NULL) {

			if (i2->src.amode == REGI && i2->src.areg == dr1) {

				if ((i2->flags & LENB) == 0)
					goto end24;

				i2->src.amode |= DEC;

			    	delinst(bp, i1);
			    	DBG(printf("%d ", __LINE__))
			    	return TRUE;
			}
			if (i2->dst.amode == REGI && i2->dst.areg == dr1) {

				if ((i2->flags & LENB) == 0)
					goto end24;

				i2->dst.amode |= DEC;

			    	delinst(bp, i1);
			    	DBG(printf("%d ", __LINE__))
			    	return TRUE;
			}

			if (uses(i2, dr1))
				goto end24;

			if (i2->next == NULL)
				goto end24;
			else
				i2 = i2->next;

		}
	}
end24:

	/*
	 *	sub.l	#2, Am
	 *	... stuff ...
	 *	???.w	..(Am)..	=>	???.w	..-(Am)..
	 *
	 *	Nothing in "stuff" can refer to Am.
	 */
	if ((op1 == SUB) && (i1->flags & LENL) &&
	    (sm1 == IMM) && (i1->src.disp == 2) &&
	    (dm1 == REG) && ISA(dr1)) {

		while (i2 != NULL) {

			if (i2->src.amode == REGI && i2->src.areg == dr1) {

				if ((i2->flags & LENW) == 0)
					goto end26;

				i2->src.amode |= DEC;

			    	delinst(bp, i1);
			    	DBG(printf("%d ", __LINE__))
			    	return TRUE;
			}
			if (i2->dst.amode == REGI && i2->dst.areg == dr1) {

				if ((i2->flags & LENW) == 0)
					goto end26;

				i2->dst.amode |= DEC;

			    	delinst(bp, i1);
			    	DBG(printf("%d ", __LINE__))
			    	return TRUE;
			}

			if (uses(i2, dr1))
				goto end26;

			if (i2->next == NULL)
				goto end26;
			else
				i2 = i2->next;

		}
	}
end26:

	/*
	 *	sub.l	#4, Am
	 *	... stuff ...
	 *	???.l	..(Am)..	=>	???.l	..-(Am)..
	 *
	 *	Nothing in "stuff" can refer to Am.
	 */
	if ((op1 == SUB) && (i1->flags & LENL) &&
	    (sm1 == IMM) && (i1->src.disp == 4) &&
	    (dm1 == REG) && ISA(dr1)) {

		while (i2 != NULL) {

			if (i2->src.amode == REGI && i2->src.areg == dr1) {

				if ((i2->flags & LENL) == 0)
					goto end28;

				i2->src.amode |= DEC;

			    	delinst(bp, i1);
			    	DBG(printf("%d ", __LINE__))
			    	return TRUE;
			}
			if (i2->dst.amode == REGI && i2->dst.areg == dr1) {

				if ((i2->flags & LENL) == 0)
					goto end28;

				i2->dst.amode |= DEC;

			    	delinst(bp, i1);
			    	DBG(printf("%d ", __LINE__))
			    	return TRUE;
			}

			if (uses(i2, dr1))
				goto end28;

			if (i2->next == NULL)
				goto end28;
			else
				i2 = i2->next;

		}
	}
end28:

	return FALSE;
}

/*
 * peep2(bp) - scan blocks starting at 'bp'
 */
bool
peep2(bp)
register BLOCK	*bp;
{
	register INST	*ip;
	register bool	changed = FALSE;

	DBG(printf("p2 :"))

	for (; bp != NULL ;bp = bp->next) {
		for (ip = bp->first; ip != NULL && ip->next != NULL ;) {
			if (ipeep2(bp, ip)) {
				changed = TRUE;
				s_peep2++;
				bprep(bp);
				/*
				 * If we had a match, then either instruction
				 * may have been deleted, so the safe thing to
				 * do is to go to the next block.
				 */
				break;
			} else
				ip = ip->next;
		}
	}
	DBG(printf("\n"); fflush(stdout))
	return changed;
}

/*
 * widened(ip, dn) - was the index in 'dn' widened from a word by an
 * ext.l in the few instructions before 'ip'?  A genuine long index
 * (a register long) has no such ext.
 */
static bool
widened(ip, dn)
register INST	*ip;
int		dn;
{
	register INST	*p;
	register int	n = 5;

	for (p = ip->prev; p != NULL && n-- > 0 ;p = p->prev)
		if (p->opcode == EXT && (p->flags & LENL))
			return TRUE;
	return FALSE;
}

/*
 * feeds_addr(ip) - does the shift at 'ip' feed address arithmetic?
 *
 * True when the next instruction adds an immediate/symbolic base to the
 * shifted register (the array-indexing idiom).  The asl.w/ext.l swap and
 * the ext-motion rewrite apply only in that case.
 */
/*
 * opnd_refs(op, r) - does operand 'op' name register 'r'?
 */
static	int
opnd_refs(op, r)
struct	opnd	*op;
int	r;
{
	int	m = M(op->amode);

	if (op->amode == NONE)
		return FALSE;
	if ((op->amode == REG || m == REGI || m == REGID || m == REGIDX) &&
	    op->areg == r)
		return TRUE;
	return (m == REGIDX || m == PCDX) && op->ireg == r;
}

int
feeds_addr(ip)
INST	*ip;
{
	register INST	*ni = ip->next;
	int		n;

	if (ni == NULL || ip->dst.amode != REG)
		return FALSE;

	/* skip an ext.l of the same register (pre-swap shape) */
	if (ni->opcode == EXT && (ni->flags & LENL) &&
	    ni->src.amode == REG && ni->src.areg == ip->dst.areg)
		ni = ni->next;

	if (ni == NULL)
		return FALSE;

	/*
	 * v123 reconstruction: the consumer need not be adjacent.  For a
	 * two-dimensional access the original scales the inner index first
	 * and only then computes the row base in another register, so the
	 * add that uses the shifted value sits several instructions later:
	 *
	 *	move.w	d4, d0		asl.w #1,d0	<- the shift
	 *	move.w	d3, d1		  ..		<- row base, untouched
	 *	muls.w	#26, d1		  ..
	 *	add.l	#base, d1	  ..
	 *	movea.l	d1, a0		  ..
	 *	adda.l	d0, a0				<- the consumer
	 *
	 * Skip forward over instructions that neither read nor write the
	 * shifted register.  Anything that touches it ends the search, so a
	 * value genuinely used for something else still reads as FALSE.
	 */
	for (n = 0; n < 8 && ni != NULL; n++) {
		if (opnd_refs(&ni->src, ip->dst.areg) ||
		    opnd_refs(&ni->dst, ip->dst.areg))
			break;
		ni = ni->next;
	}

	if (ni == NULL)
		return FALSE;

	if (ni->opcode == ADD && (ni->flags & LENL) &&
	    (ni->src.amode == IMM || ni->src.amode == (IMM|SYMB) ||
	     (ni->src.amode == REG && ISA(ni->src.areg)) ||
	     M(ni->src.amode) == REGI || M(ni->src.amode) == REGID) &&
	    ni->dst.amode == REG && ni->dst.areg == ip->dst.areg)
		return TRUE;

	/* adda.l Dn, Am - the shifted value added INTO an address register.
	 * This is address arithmetic by construction: nothing else adds a
	 * scaled index to an An. */
	if (ni->opcode == ADD && (ni->flags & LENL) &&
	    ni->src.amode == REG && ni->src.areg == ip->dst.areg &&
	    ni->dst.amode == REG && ISA(ni->dst.areg))
		return TRUE;

	/* indexed lea (frame arrays and register pointers) */
	if (ni->opcode == LEA && M(ni->src.amode) == REGIDX &&
	    ni->src.ireg == ip->dst.areg)
		return TRUE;

	/* the shifted value used straight as an EA index */
	return (M(ni->src.amode) == REGIDX && ni->src.ireg == ip->dst.areg) ||
	       (M(ni->dst.amode) == REGIDX && ni->dst.ireg == ip->dst.areg);
}

/*
 * dupop(op) - deep-copy an operand (duplicating any symbol string)
 */
struct opnd
dupop(op)
struct	opnd	*op;
{
	struct	opnd	n;

	n = *op;
	if (is_astr(n.amode) && n.astr != NULL)
		n.astr = strsave(n.astr);
	return n;
}
