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

#ifndef ARCTRACKER_ARCTRACKER_H
#define ARCTRACKER_ARCTRACKER_H

#include "concurrency/threads.h"
#include "portaudio.h"
#include "audio_export/audio_export.h"
#include "player/player.h"
#include "portaudio/portaudio_api.h"
#include "ui/player_event_queue.h"

typedef enum {
    IDLE, RENDERING, WRITING, COMPLETE, FAILED
} export_state_t;

typedef struct {
    player_t *player;
    player_event_queue_t *event_queue;
    bool stream_started;
    PaStream *pa_stream;
    double sample_rate;
    double reported_latency;
} playback_audio_subsystem_t;

typedef struct {
    player_t *player;
    player_event_queue_t *event_queue;
    bool thread_active;
    arc_thread_t audio_thread;
    wav_export_t wav_export;
} export_audio_subsystem_t;

typedef struct arctracker_handle {
    bool portaudio_initialised;
    portaudio_config_t audio_config;
    module_t *module;
    playback_audio_subsystem_t playback;
    export_audio_subsystem_t export;
    export_state_t export_state;
    midi_command_queue_t *midi_queue;
} arctracker_t;

#endif //ARCTRACKER_ARCTRACKER_H
