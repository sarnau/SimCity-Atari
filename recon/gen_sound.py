#!/usr/bin/env python3
"""gen_sound.py - reconstruct the sound driver as a byte-exact `dc.b` region for the runnable build.

sound.s is the one hand-asm module that cannot be translated-and-linked: the driver sets
a3 = 0x42026 (via `lea -0x69c(pc),a3`) and addresses its state by FIXED offsets from a3 - state
interleaved with the code (snd_tempo @0x426bc, the psg shadows @0x428da, ...).  So the whole region
must keep its exact byte layout, which JAS's instruction re-encoding (jsr->PC-relative, branch
auto-sizing) destroys.  The robust answer: emit the region as verbatim `dc.b` (never optimised, so
byte-exact by construction) and patch only the handful of absolute references that must relocate.

The disassembly (not byte-scanning, which is fooled by data) gives exactly these executed-code refs:
  * internal `jsr play_sound` (0x4264e) / `jsr voice_free_sound` (0x4267a) - both in the region, so
    they become `dc.l` to labels planted in the blob;
  * external `tst.w g_sound_enabled` (0x5951e) - `dc.l _g_sound_enabled`, relocated at link;
  * the ST hardware registers (psg 0xFF88xx, vid_sync 0xFF820A, mfp 0xFFFA01) - absolute but FIXED
    in every build, so they stay verbatim.
Every other reference is a relative `bsr`/branch or a PC-relative / a3-relative data access - all
position-independent within the verbatim blob, so they need no patch.

The region spans 0x425ac..0x430bc - the driver's code, and no more.  a3 comes out 0x696 BELOW
it, because `lea -0x69c(pc),a3` is PC-relative and so computes the same base wherever the blob
lands; the 0x696 bytes it points into are never dereferenced, since the smallest a3 offset the
driver uses is 0x696 itself (checked by disassembling the region: displacements run 1686..4244).
Dumping from 0x42026 to "keep the layout" duplicated 1414 bytes of render.s's tail - blit_offscreen
and masked_offscreen_blit - which the translated render.s already supplies, and that duplication
was most of the runnable link's remaining size gap.

Usage:  python3 recon/gen_sound.py [out.s]   (reads SIMCITY.PRG directly; nothing needs to run)
"""
import sys

# END is 0x430be, not 0x430bc: g_snd_voice_noise at 0x430b8 is SIX bytes, and mouse.s's first
# item (g_linea_base) starts at 0x430be.  Two bytes short left a hole exactly there, which is
# where the linked image stopped matching.
BASE, END = 0x425ac, 0x430be

# entry points that need a global label (C / other modules call them; the jsr patches target two)
ENTRIES = {0x425ac:'play_bulldoze_sound',0x425d4:'play_drag_tick_sound',0x425ec:'play_helicopter_sound',
 0x42614:'sound2_helicopter_play',0x4262c:'sound_stop',0x4264e:'play_sound',0x4267a:'voice_free_sound',0x42692:'sound_vbl',
 0x426a0:'super_silence_sound',0x426ae:'load_dispatch_sound',0x426c0:'sound_player',0x42872:'snd_silence',
 0x428fa:'load_voice_sound',0x42a4a:'sequencer_sound',0x42a72:'voice1_update_sound',
 0x42b2c:'voice2_update_sound',0x42be6:'voice3_update_sound',0x4309c:'sound_lfsr',
 # Data inside the region that the hand-asm names by symbol.  It needs a label of its
 # own, or the reference truncates onto snd_voice_table (both `_snd_voi`).
 0x428f6:'snd_voice0_active'}

# The symbol names here MUST be the ones ENTRIES defines, not the Ghidra names: Sozobon
# truncates to 8 characters, so `_sound_voice_free` bound to sound_vbl (both `_sound_v`) and
# every "is this voice free?" call in the blob jumped into the VBL handler instead.
# recon/check_asm_symbols.py checks for this.
# absolute-reference patch sites: instr_addr -> symbol.  The operand (4-byte address) sits at
# instr_addr+2 after a one-word opcode; keep the opcode verbatim, relocate the address to `symbol`.
PATCHES = {0x425ac:'_g_sound_enabled',0x425b8:'_voice_free_sound',0x425ca:'_play_sound',
 0x425d4:'_g_sound_enabled',0x425e2:'_play_sound',0x425ec:'_g_sound_enabled',0x425f8:'_voice_free_sound',
 0x4260a:'_play_sound',0x42614:'_g_sound_enabled',0x42622:'_play_sound',
 # `movea.l #snd_voice0_active,%a0` at the head of voice_free_sound.  Without a patch its
 # operand went out as four dc.b of the LOADED address, so LD had nothing to relocate and the
 # one relocation entry the shipped file has that ours did not was exactly this longword -
 # which at run time would have left a0 pointing 0x30000 short of the flag.
 0x4267e:'_snd_voice0_active'}

def read_region():
    """The shipped bytes for BASE..END, straight out of SIMCITY.PRG with its GEMDOS
    relocation chain applied.

    This used to read from GhidraMCP, which meant `make link` produced whatever program the
    Ghidra GUI happened to have open - and when that became a different binary it failed with
    a KeyError, having come within one response-shape change of writing another program's
    bytes into the sound driver.  Nothing here needs to be running now."""
    import os, struct
    repo = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    prg = open(os.path.join(repo, "simcity", "SIMCITY.PRG"), "rb").read()
    _, ts, ds, bs, ss = struct.unpack(">HIIII", prg[:18])
    img = bytearray(prg[0x1C:0x1C + ts + ds])
    r = 0x1C + ts + ds + ss
    first = struct.unpack(">I", prg[r:r + 4])[0]
    r += 4
    if first:
        off = first
        img[off:off+4] = struct.pack(">I", struct.unpack(">I", img[off:off+4])[0] + 0x30000)
        while r < len(prg):
            b = prg[r]; r += 1
            if b == 0:
                break
            if b == 1:
                off += 254; continue
            off += b
            img[off:off+4] = struct.pack(">I", struct.unpack(">I", img[off:off+4])[0] + 0x30000)
    return bytes(img[BASE - 0x30000:END - 0x30000])

def main():
    r = read_region()
    out = ["\t.text", "; ==== sound driver: byte-exact region 0x%05x..0x%05x ====" % (BASE, END)]
    buf = []
    def flush():
        if buf:
            out.append("\tdc.b\t" + ",".join(str(b) for b in buf)); buf.clear()
    a = BASE
    while a < END:
        if a in ENTRIES:
            flush(); out += [".globl _%s" % ENTRIES[a], "_%s:" % ENTRIES[a]]
        if a in PATCHES:                              # opcode word verbatim, address relocated
            flush()
            i = a - BASE
            out.append("\tdc.b\t%d,%d" % (r[i], r[i+1]))
            out.append("\tdc.l\t%s" % PATCHES[a])
            a += 6; continue
        buf.append(r[a - BASE]); a += 1
    flush()
    text = "\r\n".join(out) + "\r\n"
    dst = sys.argv[1] if len(sys.argv) > 1 else None
    if dst:
        open(dst, "w", newline="").write(text)
        sys.stderr.write("wrote %s (%d bytes region, %d labels, %d patches)\n"
                         % (dst, END - BASE, len(ENTRIES), len(PATCHES)))
    else:
        sys.stdout.write(text)

if __name__ == "__main__":
    main()
