/*
 * sound.c - Sound C wrappers  (Track B reconstruction, Phase 4)
 *
 * Hand-cleaned from the Ghidra decompile (all three are C - they open with LINK).  The
 * thin C entry points onto the David Whittaker YM2149 driver, whose engine (sound_player,
 * sequencer_sound, load_voice_sound, sound_voice[123]_update, snd_silence, sound_lfsr,
 * ...) is hand-written 68000 assembly and lives in asm/sound.s.
 *
 * play_sound / sound_stop bracket the driver with an inline GEMDOS trap #1 (Super(0) ...
 * Super(ssp)) so it runs in supervisor mode for direct PSG register access; the sound
 * arguments reach the asm routines in registers.  Sozobon C: int = 16-bit.
 */
#include "../include/simcity.h"

/* Play a one-shot effect on voice 0, if sound is on and the voice is free. */
void play_sfx(effect)
SOUND_FX effect;
{
    if (g_sound_enabled != NO && voice_free_sound(0) != 0)
        play_sound(effect, 0);
}

/* play_sound is NOT reconstructed here: it lives inside the byte-exact sound region that
   recon/gen_sound.py emits (the original is at 0x4264e, within 0x42026-0x430bc), so defining it
   again in C produced two definitions of one symbol and the linker silently kept one.  The
   original also passes its two arguments to the driver in REGISTERS - `move.w 8(a6),d0` /
   `move.w 10(a6),d1` before the call - which a C body cannot express, so the C version was
   dispatching sound requests with no arguments at all.  Declared in simcity.h; defined by the
   region.  play_sfx below is genuinely C and stays here. */

/* sound_stop @0x4262c is hand-written assembly - src/asm/sound.s - like play_sound next
   to it: both inline GEMDOS Super as `trap #1` rather than calling the gemdos()
   dispatcher, which no C body expresses. */

