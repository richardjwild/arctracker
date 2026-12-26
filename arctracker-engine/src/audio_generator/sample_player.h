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

#ifndef ARCTRACKER_RESAMPLE_H
#define ARCTRACKER_RESAMPLE_H

#include "playback_policy.h"
#include "audio_out/audio_channel.h"
#include "audio_out/interpolation_type.h"
#include "player/lfo.h"

typedef struct {
    float phase_increment_per_period;
    double fine_tuning;
    int sample_length;
    bool sample_repeats;
    int repeat_start;
    int repeat_length;
    const float *sample_data;
} player_sample_t;

typedef struct {
    uint32_t offset;
    uint32_t length;
} player_sample_slice_t;

typedef struct {
    bool enabled;
    int bottom_note;
    int interval_1;
    int interval_2;
    float chord[3];
    int counter;
    int speed;
} pt_arpeggiator_state_t;

struct sampler_state {
    const float *sample_data;
    float phase_increment_per_period;
    double fine_tuning;
    bool muted;
    int sample_end;
    bool sample_repeats;
    bool repeat_cleared;
    int clear_repeat_delay;
    int repeat_length;
    int repeat_end;
    interpolation_type_t interpolation_type;
    bool relative_pitch_bend;
    float phase_accumulator;
    float period;
    float vibrato_period_modulation;
    float arpeggio_period_modulation;
    float glissando_period_modulation;
    bool pitch_slide_on;
    int pitch_slide_rate;
    float pitch_slide_factor;
    bool pitch_slide_fine;
    bool tone_portamento_on;
    float tone_portamento_target_period;
    bool glissando_on;
    int silence_delay;
    int retrigger_delay;
    pt_arpeggiator_state_t arpeggio;
    lfo_effect_t vibrato;
};

audio_generator_t sampler_init(
    int note,
    const player_sample_t *sample,
    player_sample_slice_t slice,
    const playback_policy_t *playback_policy,
    sampler_state_t *sampler_state
);

#endif // ARCTRACKER_RESAMPLE_H
