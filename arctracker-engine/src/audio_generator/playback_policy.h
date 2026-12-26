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

#ifndef ARCTRACKER_ENGINE_PLAYBACK_POLICY_H
#define ARCTRACKER_ENGINE_PLAYBACK_POLICY_H

#include <stdbool.h>
#include "audio_out/interpolation_type.h"
#include "audio_out/gainer.h"

typedef struct {
    bool initialised;
    interpolation_type_t interpolation_type;
    bool relative_pitch_bend;
    volume_mapping_type_t volume_mapping;
} playback_policy_t;

#endif //ARCTRACKER_ENGINE_PLAYBACK_POLICY_H
