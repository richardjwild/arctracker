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

#ifndef ARCTRACKER_ENGINE_PANNER_H
#define ARCTRACKER_ENGINE_PANNER_H

#include "audio_spatialiser/audio_spatialiser.h"
#include <stdint.h>

typedef struct {
    int amount;
    int rate;
} stereo_slide_t;

struct panner_state {
    uint8_t panning;
    stereo_slide_t slide;
    float left_gain;
    float right_gain;
};

audio_spatialiser_t init_panner(panner_state_t *panner_state, uint8_t initial_amount);

#endif //ARCTRACKER_ENGINE_PANNER_H
