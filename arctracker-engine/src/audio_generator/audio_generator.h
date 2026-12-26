/*
 * This file is part of the Arctracker engine.
 *
 * The Arctracker engine is free software: you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public License as
 * published by the Free Software Foundation, either version 3 of the License,
 * or (at your option) any later version.
 *
 * The Arctracker engine is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU Lesser
 * General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public License
 * along with the Arctracker engine. If not, see https://www.gnu.org/licenses/
 */

#ifndef ARCTRACKER_ENGINE_AUDIO_GENERATOR_H
#define ARCTRACKER_ENGINE_AUDIO_GENERATOR_H
#include <stdbool.h>
#include "player/lfo.h"

typedef struct sampler_state sampler_state_t;

typedef union {
    sampler_state_t *sampler;
} audio_generator_state_t;

/**************************************************************************************************
 * An audio generator is required to provide valid function pointers for all of these functions,  *
 * although the only one that is required to do anything is generate_audio. This one is called    *
 * by the audio subsystem when it requires the generator to place the requested number of sample  *
 * frames in the channel buffer.                                                                  *
 *                                                                                                *
 * The tick function is called on every tick, including tick zero, and gives the generator its    *
 * opportunity to update its internal state if it needs to. This might be so that it can          *
 * implement vibrato, pitch slides, etc. If the generator does not need to do anything here, it   *
 * is free to do nothing.                                                                         *
 *                                                                                                *
 * The remaining functions are called in response to tracker commands, and are there to control   *
 * generator effects such as the aforementioned vibrato, pitch slides, etc. The generator may or  *
 * may not implement these effects. If not, it is once again free to do nothing when any of these *
 * functions are called.                                                                          *
 *                                                                                                *
 * The null audio generator is attached to a channel by default, when no other sound is playing.  *
 * Its generate_audio function always writes zeros to the channel buffer, and none of its other   *
 * functions do anything.                                                                         *
 *************************************************************************************************/

typedef struct {
    audio_generator_state_t state;
    bool (*generate_audio)(audio_generator_state_t *state, float *channel_buffer, unsigned int frames_requested);
    void (*tick)(audio_generator_state_t *state, int ticks, int ticks_per_event);
    void (*pitch_slide_on)(audio_generator_state_t *state, int slide_rate, bool fine);
    void (*pitch_slide_off)(audio_generator_state_t *state);
    void (*set_tone_portamento_target)(audio_generator_state_t *state, int target_note);
    void (*tone_portamento_on)(audio_generator_state_t *state, int slide_rate);
    void (*tone_portamento_off)(audio_generator_state_t *state);
    void (*vibrato_on)(audio_generator_state_t *state, int rate, int depth, pt_waveform_t waveform, bool retrigger);
    void (*vibrato_off)(audio_generator_state_t *state);
    void (*arpeggio_on)(audio_generator_state_t *state, int root_note, int interval_1, int interval_2, int speed);
    void (*arpeggio_off)(audio_generator_state_t *state);
    void (*set_glissando)(audio_generator_state_t *state, bool enabled);
    void (*silence_after_delay)(audio_generator_state_t *state, int ticks);
    void (*retrigger)(audio_generator_state_t *state, int ticks);
    void (*advance_phase)(audio_generator_state_t *state, int frames);
    void (*clear_repeat)(audio_generator_state_t *state, int ticks);
    void (*cancel_clear_repeat)(audio_generator_state_t *state);
} audio_generator_t;

audio_generator_t null_audio_generator(void);

#endif //ARCTRACKER_ENGINE_AUDIO_GENERATOR_H
