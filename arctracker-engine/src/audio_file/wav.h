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

#ifndef ARCTRACKER_ENGINE_WAV_H
#define ARCTRACKER_ENGINE_WAV_H
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    int sample_rate;
    int channels;
    int bits_per_sample;
    int frames;
    int16_t *pcm16;
} wav_pcm16_t;

typedef struct {
    float *audio_data;
    uint32_t frames;
    int sample_rate;
} audio_t;

bool wav_write_pcm16(const char *filename, const wav_pcm16_t *wav);

audio_t wav_read_audio(const uint8_t *base_addr, size_t loaded_data_size);

#endif //ARCTRACKER_ENGINE_WAV_H
