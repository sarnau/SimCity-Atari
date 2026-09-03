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
position-independent within the verbatim blob, so they need no patch.  a3 = 0x42026 lands 0x696
below snd_tempo, in unrelated code that the driver never dereferences (min a3 offset is 0x696); it
is kept only as verbatim layout padding so the `lea -0x69c(pc),a3` still computes the right base.

The region spans 0x42026..0x430bc (covers the max a3 access 0x430ba, i.e. through sound_lfsr).

Usage:  python3 recon/gen_sound.py [out.s]   (needs GhidraMCP at 127.0.0.1:8089 to read the bytes)
"""
import sys, urllib.request, json

BASE, END = 0x42026, 0x430bc

# entry points that need a global label (C / other modules call them; the jsr patches target two)
ENTRIES = {0x425ac:'play_bulldoze_sound',0x425d4:'play_drag_tick_sound',0x425ec:'play_helicopter_sound',
 0x42614:'sound2_helicopter_play',0x4262c:'sound_stop',0x4264e:'play_sound',0x4267a:'voice_free_sound',0x42692:'sound_vbl',
 0x426a0:'super_silence_sound',0x426ae:'load_dispatch_sound',0x426c0:'sound_player',0x42872:'snd_silence',
 0x428fa:'load_voice_sound',0x42a4a:'sequencer_sound',0x42a72:'voice1_update_sound',
 0x42b2c:'voice2_update_sound',0x42be6:'voice3_update_sound',0x4309c:'sound_lfsr'}

# absolute-reference patch sites: instr_addr -> symbol.  The operand (4-byte address) sits at
# instr_addr+2 after a one-word opcode; keep the opcode verbatim, relocate the address to `symbol`.
PATCHES = {0x425ac:'_g_sound_enabled',0x425b8:'_sound_voice_free',0x425ca:'_play_sound',
 0x425d4:'_g_sound_enabled',0x425e2:'_play_sound',0x425ec:'_g_sound_enabled',0x425f8:'_sound_voice_free',
 0x4260a:'_play_sound',0x42614:'_g_sound_enabled',0x42622:'_play_sound'}

def read_region():
    out = b''; a = BASE
    while a < END:
        k = min(END - a, 4096)
        out += bytes(json.load(urllib.request.urlopen(
            "http://127.0.0.1:8089/read_memory?address=0x%x&length=%d" % (a, k)))['data'])
        a += k
    return out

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
