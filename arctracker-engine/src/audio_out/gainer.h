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

#ifndef ARCTRACKER_ENGINE_GAINER_H
#define ARCTRACKER_ENGINE_GAINER_H

#include <stdbool.h>
#include "volume_mapping_type.h"
#include "player/lfo.h"

#define INTERNAL_VOLUME_MAX 255

typedef struct {
    bool initialised;
    float exponential[INTERNAL_VOLUME_MAX + 1];
    float linear[INTERNAL_VOLUME_MAX + 1];
} gain_curves_t;

typedef struct {
    int volume;
    double gain;
    double frame_gain_delta;
    int modulation;
    int slide_rate;
    bool slide_fine;
    lfo_effect_t tremolo;
    volume_mapping_type_t volume_mapping;
    const gain_curves_t *gain_curves;
} gainer_state_t;

void gainer_init_curves(gain_curves_t *gain_curves);

gainer_state_t gainer_init(const gain_curves_t *gain_curves, volume_mapping_type_t volume_mapping);

void gainer_apply(gainer_state_t *state, float *channel_buffer, unsigned int frames_requested);

void gainer_tick(gainer_state_t *state, int ticks, unsigned long tick_duration_frames);

void gainer_set_volume(gainer_state_t *state, int volume);

void gainer_volume_slide_on(gainer_state_t *state, int slide_rate, bool fine);

void gainer_volume_slide_off(gainer_state_t *state);

void gainer_tremolo_on(gainer_state_t *state, int rate, int depth, pt_waveform_t waveform, bool retrigger);

void gainer_tremolo_off(gainer_state_t *state);

void gainer_midi_note_on(gainer_state_t *state, int volume);

void gainer_set_volume_mapping(gainer_state_t *state, volume_mapping_type_t volume_mapping_type);

#endif //ARCTRACKER_ENGINE_GAINER_H
