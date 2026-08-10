* geom.s - Rectangle geometry helper (rect_equal).
*
* Hand-written 68000 assembly (a leaf function reading its GRECT args SP-relative, no LINK
* frame).  Simple enough to be C, but the original is asm, so it is kept as assembly (never
* reconstructed as C).  Symbolic listing generated from Ghidra by recon/gen_asm.py.

* ---- rect_equal @ 0x31a44 ----
rect_equal:
         movea.l (0x4,SP),A0
         movea.l (0x8,SP),A1
         cmpm.l (A0)+,(A1)+
         bne.b 0x00031a40
         cmpm.l (A0)+,(A1)+
         bne.b 0x00031a40
         moveq 0x1,D0
         rts
