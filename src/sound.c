/*
 * sound.c - Sound C wrappers  (Track B reconstruction, Phase 4)
 *
 * Hand-cleaned from the Ghidra decompile (all three are C - they open with LINK).  The
 * thin C entry points onto the David Whittaker YM2149 driver, whose engine (sound_player,
 * sound_sequencer, sound_load_voice, sound_voice[123]_update, sound_silence, sound_lfsr,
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
    if (g_sound_enabled != NO && sound_voice_free(0) != 0)
        play_sound(effect, 0);
}

/* Dispatch a sound/tune through the driver, in supervisor mode. */
void play_sound(sound, arg)
SOUND_FX sound;
short arg;
{
    (void)sound; (void)arg;      /* passed on to sound_load_dispatch via registers */
    /* trap #1: ssp = Super(0);  -- enter supervisor mode */
    sound_load_dispatch();
    /* trap #1: Super(ssp);      -- back to user mode */
}

/* Silence all three PSG voices, in supervisor mode. */
void sound_stop()
{
    /* trap #1: ssp = Super(0); */
    sound_silence_super();
    /* trap #1: Super(ssp); */
}
