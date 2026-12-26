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

#ifndef ARCTRACKER_UI_H
#define ARCTRACKER_UI_H

#include <stdbool.h>
#define TUNE_NAME_MAX_LEN 65
#define AUTHOR_NAME_MAX_LEN 65
#define MAX_LEN_SAMPLENAME 33
#define NUM_SAMPLE_SLICES 256
#define MAX_TRACKS 256

typedef struct ui_sample_info {
    int sample_index;
    int sample_length;
    float sample_rate;
    int base_note;
    int fine_tuning;
} ui_sample_info_t;

typedef struct {
    uint32_t offset;
    uint32_t length;
} ui_sample_slice_t;

typedef struct ui_instrument_info {
    bool assigned;
    char name[MAX_LEN_SAMPLENAME];
    int default_volume;
    int transpose;
    bool repeats;
    int repeat_start;
    int repeat_end;
    ui_sample_info_t sample_info;
    ui_sample_slice_t sample_slices[NUM_SAMPLE_SLICES];
} ui_instrument_info_t;

typedef struct ui_instrument_update {
    bool assigned;
    const char name[MAX_LEN_SAMPLENAME];
    int default_volume;
    int base_note;
    int fine_tuning;
    int transpose;
    int sample_index;
    bool repeats;
    int repeat_start;
    int repeat_end;
} ui_instrument_update_t;

typedef struct ui_track_state {
    bool muted;
    int panning;
    int effects_displayed;
} ui_track_state_t;

typedef enum ui_interpolation_type {
    ARCTRACKER = 0, ARCHIMEDES = 1,
} ui_interpolation_type_t;

typedef enum ui_volume_mapping_type {
    UI_VOLUME_ARCHIMEDES = 0, UI_VOLUME_AMIGA = 1,
} ui_volume_mapping_type_t;

typedef struct ui_module_info {
    char name[TUNE_NAME_MAX_LEN];
    char author[AUTHOR_NAME_MAX_LEN];
    int num_tracks;
    int tune_length;
    int num_patterns;
    float master_gain;
    int default_pattern_length;
    int lines_per_beat;
    int initial_bpm;
    ui_interpolation_type_t interpolation_type;
    ui_volume_mapping_type_t volume_mapping_type;
    bool relative_pitch_bend;
} ui_module_info_t;

typedef struct ui_effect {
    int effect_code[2];
    int effect_data[2];
} ui_effect_t;

typedef struct ui_pattern_event {
    int note;
    int sample_no;
    ui_effect_t effects[4];
} ui_pattern_event_t;

typedef struct ui_transport_state {
    bool playing;
    bool playback_available;
    bool looping;
    int sequence_pos;
    int pattern_index;
    int pattern_no;
    int pattern_length;
    int current_bpm;
} ui_transport_state_t;

typedef struct ui_export_state {
    bool running;
    int percent_complete;
    bool failed;
    char error_message[256];
} ui_export_state_t;

typedef struct ui_peak_level {
    float left;
    float right;
} ui_peak_level_t;

typedef struct ui_audio_device_info {
    int device_index;
    char name[256];
    char host_api_name[256];
} ui_audio_device_info_t;

typedef struct ui_midi_device_info {
    char name[128];
} ui_midi_device_info_t;

typedef struct {
    bool running;
    double sample_rate;
    double reported_latency;
} ui_playback_state_t;

#endif //ARCTRACKER_UI_H
