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

#ifndef ARCTRACKER_ENGINE_AUDIO_SPATIALISER_H
#define ARCTRACKER_ENGINE_AUDIO_SPATIALISER_H

#include <stdint.h>
#include <stdbool.h>
#include "audio_out/stereo_frame.h"

typedef struct panner_state panner_state_t;

typedef union {
    panner_state_t *panner;
} audio_spatialiser_state_t;

typedef struct {
    audio_spatialiser_state_t state;
    void (*spatialise)(audio_spatialiser_state_t *state, const float *mono, stereo_frame_t *stereo, unsigned int num_frames);
    void (*set_amount)(audio_spatialiser_state_t *state, uint8_t amount);
    uint8_t (*get_amount)(audio_spatialiser_state_t *state);
    void (*slide_on)(audio_spatialiser_state_t *state, int slide_rate, int slide_amount, bool dtt_mode);
    void (*slide_off)(audio_spatialiser_state_t *state);
    void (*tick)(audio_spatialiser_state_t *state, int tick, int ticks_per_event);
} audio_spatialiser_t;

#endif //ARCTRACKER_ENGINE_AUDIO_SPATIALISER_H
