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

#ifndef ARCTRACKER_PORTAUDIO_H
#define ARCTRACKER_PORTAUDIO_H

#include "portaudio.h"
#include <stdbool.h>

#define AUDIO_DEVICE_NAME_SIZE 256
#define HOST_API_NAME_SIZE 256
#define DEFAULT_PORTAUDIO_DEVICE_INDEX (-1)

typedef struct {
    int device_index;
    char name[AUDIO_DEVICE_NAME_SIZE];
    char host_api_name[HOST_API_NAME_SIZE];
    double sample_rate;
} portaudio_config_t;

typedef struct {
    int device_index;
    char name[AUDIO_DEVICE_NAME_SIZE];
    char host_api_name[HOST_API_NAME_SIZE];
} audio_device_info_t;

typedef struct {
    bool success;
    double sample_rate;
    double reported_latency;
} open_stream_result_t;

open_stream_result_t open_portaudio_stream(const portaudio_config_t *config, PaStream **pa_stream, PaStreamCallback *callback, void *user_data);

bool start_portaudio_stream(PaStream *pa_stream);

void close_portaudio_stream(PaStream *pa_stream);

bool start_portaudio(void);

bool stop_portaudio(void);

int get_available_output_count(void);

bool get_available_outputs(audio_device_info_t *available_outputs, int requested_outputs);

#endif //ARCTRACKER_PORTAUDIO_H
