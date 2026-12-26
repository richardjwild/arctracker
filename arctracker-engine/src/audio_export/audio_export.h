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

#ifndef ARCTRACKER_API_WAV_H
#define ARCTRACKER_API_WAV_H

#include <stdbool.h>
#include <stdint.h>

#define MAX_FILE_PATH_LENGTH 4096

typedef struct {
    char output_filename[MAX_FILE_PATH_LENGTH];
    unsigned long frames_written;
    unsigned long data_capacity;
    float *audio_buffer;
    unsigned long audio_buffer_size;
    int sample_rate;
    int16_t *audio_data;
} wav_export_t;

bool export_init(const char *output_filename, double sample_rate, wav_export_t *wav_export);

bool export_collect_audio(wav_export_t *wav_export, unsigned long frames_in_buffer);

bool export_finish(wav_export_t *wav_export);

#endif //ARCTRACKER_API_WAV_H
