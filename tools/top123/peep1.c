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
 * Single-instruction peephole optimizations and the overall driver routine.
 */

#include "top.h"
static bool peep1();
static bool ipeep1();


void
peep(bp)
register BLOCK	*bp;
{
	bool	peep2(), peep3();
	extern	BLOCK	*fhead;
	register bool	changed;

	peep1(bp);

	/*
	 * Loop until no more changes are made. After each change, do
	 * live/dead analysis or the data gets old. In each loop, make
	 * at most one change.
	 */
	do {
		changed = peep3(bp);

		if (!changed)
			changed = peep2(bp);

		if (!changed)
			changed = peep1(bp);

		rhealth(fhead, FALSE);

	} while (changed);
}

/*
 * is_epilog(ip) - does 'ip' begin a function epilogue?
 * (rts, unlk, or a register pop - movem or a single move from (sp)+)
 */
static	bool
is_epilog(ip)
register INST	*ip;
{
	if (ip->opcode == RTS || ip->opcode == UNLK)
		return TRUE;
	if (ip->opcode == MOVEM && ip->src.amode == (REGI|INC))
		return TRUE;
	if (ip->opcode == MOVE && ip->src.amode == (REGI|INC) &&
	    ip->src.areg == SP &&
	    ip->dst.amode == REG && ip->dst.areg >= D3)
		return TRUE;
	return FALSE;
}

/*
 * d0_wide_const() - does this function load a constant into d0 that will not
 * fit in a moveq?  v121 keeps `moveq #0,d0' for the return-zero of such a
 * function and writes clr.w in every other one.  Counting every return-zero
 * that reaches the epilogue in SIMCITY.PRG, once hand-written asm and the FFP
 * library are set aside: 82 functions with no oversized d0 constant all use
 * clr.w, and the one that has one - eval_industrial's `? -1000 : 0' - keeps
 * the moveq.
 *
 * The test is D8OK, not the operand length: a small `move.w #1,d0' is only
 * waiting for the move-to-moveq rewrite below and must not count, or
 * obj_is_visible and handle_win_message lose their clr.w.
 */
static	bool
d0_wide_const()
{
	extern	BLOCK	*fhead;
	register BLOCK	*b;
	register INST	*p;

	for (b = fhead; b != NULL ;b = b->chain)
		for (p = b->first; p != NULL ;p = p->next)
			if (p->opcode == MOVE &&
			    p->src.amode == IMM && !D8OK(p->src.disp) &&
			    p->dst.amode == REG && p->dst.areg == D0)
				return TRUE;

	return FALSE;
}

/*
 * ipeep1(ip) - check for changes to the instruction 'ip'
 */
static	bool
ipeep1(bp, ip)
register BLOCK	*bp;
register INST	*ip;
{
	/*
	 * v123 reconstruction: a stack adjustment immediately before unlk is
	 * dead, because unlk reloads sp from the frame pointer -
	 *
	 *	lea	N(sp), sp	=>	...deleted...
	 *	unlk	a6			unlk	a6
	 *
	 * (and the addq/add forms of the same).  SIMCITY.PRG has 29 calls
	 * sitting directly on top of an unlk and not one surviving
	 * adjustment in front of one.
	 */
	if (ip->next != NULL && ip->next->opcode == UNLK &&
	    ip->dst.amode == REG && ip->dst.areg == SP &&
	    ((ip->opcode == LEA && M(ip->src.amode) == REGID &&
	      ip->src.areg == SP) ||
	     ((ip->opcode == ADD || ip->opcode == ADDQ) &&
	      ip->src.amode == IMM))) {
		delinst(bp, ip);
		DBG(printf("%d ", __LINE__))
		return TRUE;
	}

	/*
	 * clr.l  Dn			=> moveq.l  Dn
	 */
	if (ip->opcode == CLR && ip->src.amode == REG &&
	    ISD(ip->src.areg) && (ip->flags & LENL)) {
		ip->opcode = MOVEQ;
		ip->dst = ip->src;	/* we'll have two operands now */
		ip->src.amode = IMM;
		ip->src.disp = 0;
		DBG(printf("%d ", __LINE__))
		return TRUE;
	}

	/*
	 * move.*  #n,Dn		=> moveq.l  #n,Dn
	 *
	 * moveq is always a long operation, but as long as the immediate
	 * value is appropriate, we don't care what the original length
	 * was. Clearing upper bytes won't matter.
	 */
	if (ip->opcode == MOVE && ip->src.amode == IMM && ISD(ip->dst.areg) &&
	    D8OK(ip->src.disp)) {
	    	ip->opcode = MOVEQ;
	    	ip->flags = LENL;
		DBG(printf("%d ", __LINE__))
	    	return TRUE;
	}

	/*
	 * v123 reconstruction:
	 *
	 * moveq  #0, d0		=> clr.w  d0
	 *
	 * only immediately before the function epilogue, and only in
	 * functions the ";sret" hint marks as returning void or a word
	 * (v121 wrote clr.w for a word return-0; a long return keeps
	 * moveq so the high word stays defined).
	 */
	if (ip->opcode == MOVEQ && f_sret &&
	    ip->src.amode == IMM && ip->src.disp == 0 &&
	    ip->dst.amode == REG && ip->dst.areg == D0 &&
	    (ip->next != NULL ?
	     is_epilog(ip->next) :
	     /* block-final: only when the block falls or branches
	      * straight into the epilogue (a branch to a join like a
	      * shared ext.w keeps v121's moveq) */
	     (bp->bfall != NULL && bp->bfall->first != NULL &&
	      is_epilog(bp->bfall->first))) &&
	    !d0_wide_const()) {
		ip->opcode = CLR;
		ip->flags = LENW;
		ip->src = ip->dst;
		ip->dst.amode = 0;
		DBG(printf("%d ", __LINE__))
		return TRUE;
	}

	/*
	 * v123 reconstruction:
	 *
	 * asl.w  #1, Dn		=> add.w  Dn, Dn
	 *
	 * SIMCITY.PRG doubles word indexes with add (397 sites) and never
	 * uses asl.w #1 (0 sites; asl.w #2/#3 stay).  Same size, cycles and
	 * condition codes (for a 1-bit shift V and C agree with add).
	 */
	if (ip->opcode == ASL && ip->flags == LENW &&
	    ip->src.amode == IMM && ip->src.disp == 1 &&
	    ip->dst.amode == REG && ISD(ip->dst.areg)) {
		ip->opcode = ADD;
		ip->src.amode = REG;
		ip->src.areg = ip->dst.areg;
		DBG(printf("%d ", __LINE__))
		return TRUE;
	}

	/*
	 * add.x  #n, X 		=> addq.x  #n, X
	 *
	 * where 1 <= n <= 8
	 */
	if (ip->opcode == ADD && ip->src.amode == IMM &&
	    ip->src.disp >= 1 && ip->src.disp <= 8) {
	    	ip->opcode = ADDQ;
		/* v123 reconstruction: SIMCITY.PRG writes addq.l for address-
		 * register (incl. sp) adjustments - same size and timing on
		 * an An, but a different encoding. */
		if (ip->dst.amode == REG && ISA(ip->dst.areg))
			ip->flags = LENL;
		DBG(printf("%d ", __LINE__))
	    	return TRUE;
	}

	/*
	 * v123 reconstruction:
	 *
	 * add.x  #-n, X		=> subq.x  #n, X
	 *
	 * where 1 <= n <= 8.  SIMCITY.PRG never adds a small negative
	 * immediate (0 sites against 262 subq), so hcc's add-of-negative
	 * for a backwards pointer step is always written as a subtract.
	 */
	if (ip->opcode == ADD && ip->src.amode == IMM &&
	    ip->src.disp <= -1 && ip->src.disp >= -8) {
		ip->opcode = SUBQ;
		ip->src.disp = -ip->src.disp;
		if (ip->dst.amode == REG && ISA(ip->dst.areg))
			ip->flags = LENL;
		DBG(printf("%d ", __LINE__))
		return TRUE;
	}

	/*
	 * sub.x  #n, X 		=> subq.x  #n, X
	 *
	 * where 1 <= n <= 8
	 */
	if (ip->opcode == SUB && ip->src.amode == IMM &&
	    ip->src.disp >= 1 && ip->src.disp <= 8) {
	    	ip->opcode = SUBQ;
		/* v123 reconstruction: see the ADDQ case above. */
		if (ip->dst.amode == REG && ISA(ip->dst.areg))
			ip->flags = LENL;
		DBG(printf("%d ", __LINE__))
	    	return TRUE;
	}

	/*
	 * movem.x  Reg,-(sp)		=> move.x Reg,-(sp)
	 */
	if (ip->opcode == MOVEM && ip->src.amode == REG &&
	    ip->dst.areg == SP && ip->dst.amode == (REGI|DEC)) {
	    	ip->opcode = MOVE;
		DBG(printf("%d ", __LINE__))
	    	return TRUE;
	}

	/*
	 * movem.x  (sp)+,Reg		=> move.x (sp)+,Reg
	 */
	if (ip->opcode == MOVEM && ip->dst.amode == REG &&
	    ip->src.amode == (REGI|INC) && ip->src.areg == SP) {
	    	ip->opcode = MOVE;
		DBG(printf("%d ", __LINE__))
	    	return TRUE;
	}

	/*
	 *	add[q]	#?, Rn
	 *
	 * Remove instruction if Rn is dead. This is most often used
	 * to eliminate the fixup of SP following a function call when
	 * we're just about to return, since the "unlk" clobbers SP
	 * anyway.
	 */
	if ((ip->opcode == ADDQ || ip->opcode == ADD) && ip->src.amode == IMM &&
	     ip->dst.amode == REG) {

		if (gflag && (ip->dst.areg == SP))
			goto end1;

		if ((ip->live & RM(ip->dst.areg)) == 0) {
		     	delinst(bp, ip);
			DBG(printf("%d ", __LINE__))
		     	return TRUE;
		}
	}
end1:

	/*
	 *	move.x	X, X
	 *
	 *	Delete as long as X isn't INC or DEC
	 */
	if ((ip->opcode == MOVE) && opeq(&ip->src, &ip->dst) &&
	    ((ip->src.amode & (INC|DEC)) == 0)) {

		delinst(bp, ip);
		DBG(printf("%d ", __LINE__))
		return TRUE;
	}

	/*
	 *	move.x	Rm, Rn
	 *
	 *	Delete if Rn is dead.
	 */
	if (ip->opcode == MOVE &&
	     ip->src.amode == REG && ip->dst.amode == REG &&
	     /* v123 reconstruction: v121 keeps dead stores to saved
	      * (variable) registers - only scratch moves are deleted */
	     ((ISD(ip->dst.areg) && ip->dst.areg < D3) ||
	      (ISA(ip->dst.areg) && ip->dst.areg < A3))) {

		if ((ip->live & RM(ip->dst.areg)) == 0) {
		     	delinst(bp, ip);
			DBG(printf("%d ", __LINE__))
		     	return TRUE;
		}
	}


	/*
	 *	cmp.x	#0, X		=>	tst.x	X
	 *	beq/bne				beq/bne
	 *
	 *	Where X is not An
	 */
	if (bp->last == ip && (bp->bcode == BEQ || bp->bcode == BNE) &&
	    ip->opcode == CMP &&
	    ((ip->dst.amode != REG) || !ISA(ip->dst.areg))) {

		if (ip->src.amode == IMM && ip->src.disp == 0) {
			ip->opcode = TST;
			ip->src = ip->dst;
			ip->dst.amode = NONE;
			DBG(printf("%d ", __LINE__))
			return TRUE;
		}
	}

	/*
	 * add.x  #n, Am 		=> lea  n(Am), Am
	 *
	 * where 'n' is a valid displacement
	 */
	if (ip->opcode == ADD && ip->src.amode == IMM && ip->dst.amode == REG &&
	    ISA(ip->dst.areg) && DOK(ip->src.disp) &&
	    /* v123: adda.l #N survives only on a register variable being
	     * stepped (SIMCITY.PRG has it on a3/a4/a5 and nowhere else, all
	     * of them a pointer "+= n").  Address computations land in a
	     * scratch register, and those are always lea. */
	    (ip->dst.areg <= A2 || ip->dst.areg == A6 || ip->dst.areg == SP)) {
	    	ip->opcode = LEA;
	    	ip->flags = 0;
	    	ip->src.amode = REGID;
	    	ip->src.areg = ip->dst.areg;
		DBG(printf("%d ", __LINE__))
	    	return TRUE;
	}

	return FALSE;
}

/*
 * peep1(bp) - peephole optimizations with a window size of 1
 */
static	bool
peep1(bp)
register BLOCK	*bp;
{
	register INST	*ip;
	register bool	changed = FALSE;
	register bool	bchange;

	DBG(printf("p1: "))
	for (; bp != NULL ;bp = bp->next) {
		bchange = FALSE;
		for (ip = bp->first; ip != NULL ;ip = ip->next) {
			if (ipeep1(bp, ip)) {
				s_peep1++;
				changed = TRUE;
				bchange = TRUE;
			}
		}
		if (bchange)
			bprep(bp);
	}
	DBG(printf("\n"); fflush(stdout))
	return changed;
}
