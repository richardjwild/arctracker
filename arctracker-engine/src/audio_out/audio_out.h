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

#ifndef ARCTRACKER_WRITE_AUDIO_H
#define ARCTRACKER_WRITE_AUDIO_H

#include <stdatomic.h>
#include "audio_channel.h"
#include "audio_out/stereo_frame.h"

#define AUDIO_BUFFER_SIZE_FRAMES 512

typedef struct {
    double sample_rate;
    int num_channels;
    float master_gain;
    float *mono_channel_buffer;
    stereo_frame_t *stereo_channel_buffer;
    atomic_uint peak_l;
    atomic_uint peak_r;
    unsigned long frames_until_next_tick;
} audio_out_t;

typedef struct {
    bool success;
    const char *error_message;
} audio_out_result_t;

bool initialise_audio(audio_out_t *audio_out, int num_channels, double sample_rate, float master_gain);

void write_audio_data(audio_out_t *, audio_channel_t *, unsigned int, float *);

void destroy_audio_resources(const audio_out_t *);

#endif // ARCTRACKER_WRITE_AUDIO_H
