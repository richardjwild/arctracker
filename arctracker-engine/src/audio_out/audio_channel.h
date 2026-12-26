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

#ifndef ARCTRACKER_AUDIO_CHANNEL_H
#define ARCTRACKER_AUDIO_CHANNEL_H

#include <stdbool.h>
#include <stdint.h>
#include "audio_generator/audio_generator.h"
#include "audio_spatialiser/audio_spatialiser.h"
#include "audio_out/gainer.h"

typedef struct {
    audio_generator_t audio_generator;
    gainer_state_t gainer_state;
    audio_spatialiser_t audio_spatialiser;
    bool muted;
    float gain;
} audio_channel_t;

void audio_channel_silence(audio_channel_t *);

uint8_t audio_channel_get_stereo(audio_channel_t *);

#endif //ARCTRACKER_AUDIO_CHANNEL_H
