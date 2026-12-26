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

#ifndef ARCTRACKER_ENGINE_LFO_H
#define ARCTRACKER_ENGINE_LFO_H

#include <stdbool.h>
#include <stdint.h>

#define PT_LFO_WAVELENGTH 64

typedef enum { PT_WAVEFORM_SINE, PT_WAVEFORM_RAMP, PT_WAVEFORM_SQUARE } pt_waveform_t;

typedef struct {
    bool enabled;
    uint8_t rate;
    uint8_t depth;
    bool retrigger;
    pt_waveform_t waveform;
    uint8_t phase;
} lfo_effect_t;

void lfo_init_waveforms(void);

float lfo_pt_waveform(pt_waveform_t type, unsigned int phase);

#endif //ARCTRACKER_ENGINE_LFO_H
