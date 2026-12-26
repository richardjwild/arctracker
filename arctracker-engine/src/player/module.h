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

#ifndef ARCTRACKER_MODULE_H
#define ARCTRACKER_MODULE_H

#include <stdbool.h>
#include <stdint.h>
#include "tempo.h"
#include "audio_out/interpolation_type.h"
#include "audio_out/volume_mapping_type.h"
#include "ui/ui.h"

#define MAX_LEN_TUNE_NAME 65
#define MAX_LEN_AUTHOR 65
#define MAX_LEN_SAMPLENAME 33
#define MAX_TRACKS 256
#define MAX_PATTERNS 65536
#define MAX_SEQUENCE_LENGTH 65536
#define NUM_PATTERNS 256
#define MAX_PATTERN_LENGTH 1000
#define MAX_EFFECTS 4
#define MAX_BPM 255
#define MAX_LINES_PER_BEAT 256
#define NUM_INSTRUMENT_SLOTS 256
#define NUM_SAMPLE_SLICES 256

typedef enum
{
    NO_EFFECT = 0x0,
    PORTAMENTO_UP = 0x1,
    PORTAMENTO_DOWN = 0x2,
    TONE_PORTAMENTO = 0x3,
    VIBRATO = 0x4,
    ADVANCE_PHASE_FINE = 0x5,
    ADVANCE_PHASE = 0x6,
    TREMOLO = 0x7,
    SET_STEREO = 0x8,
    USE_SAMPLE_SLICE = 0x9,
    VOLUME_SLIDE = 0xA,
    SEQUENCE_JUMP = 0xB,
    SET_VOLUME = 0xC,
    BREAK_TO_NEXT_PATTERN = 0xD,
    SET_TICKS_PER_EVENT = 0xF,
    SET_BEATS_PER_MINUTE = 0x10,
    RELEASE_SAMPLE_LOOP = 0x12,
    SET_TICKS_PER_SECOND = 0x18,
    DSKT_STEREO_SLIDE = 0x1E,
    CHIPTUNE_ARPEGGIO = 0xE0,
    PORTAMENTO_UP_FINE = 0xE1,
    PORTAMENTO_DOWN_FINE = 0xE2,
    SET_GLISSANDO_MODE = 0xE3,
    SET_VIBRATO_WAVEFORM = 0xE4,
    DEFINE_PATTERN_LOOP = 0xE6,
    SET_TREMOLO_WAVEFORM = 0xE7,
    SET_ARPEGGIO_SPEED = 0xE8,
    RETRIGGER_SAMPLE = 0xE9,
    VOLUME_SLIDE_UP_FINE = 0xEA,
    VOLUME_SLIDE_DOWN_FINE = 0xEB,
    SILENCE_SAMPLE_AFTER_DELAY = 0xEC,
    DELAY_SAMPLE = 0xED,
    DELAY_NEXT_EVENT = 0xEE,
} command_t;

typedef struct
{
    command_t command;
    uint8_t data;
} effect_t;

typedef struct
{
    int note;
    int instrument_no;
    effect_t effects[4];
} event_t;

typedef struct
{
    int num_lines;
    int line_capacity;
    event_t *events;
} pattern_t;

typedef struct {
    uint32_t offset;
    uint32_t length;
} sample_slice_t;

typedef struct {
    bool assigned;
    char name[MAX_LEN_SAMPLENAME];
    uint8_t default_volume;
    int transpose;
    bool repeats;
    int repeat_offset;
    int repeat_length;
    int sample_index;
    sample_slice_t sample_slices[NUM_SAMPLE_SLICES];
} instrument_t;

typedef struct
{
    int sample_length;
    float sample_rate;
    uint8_t base_note;
    int8_t finetune;
    const float *sample_data;
} sample_t;

typedef struct {
    bool muted;
    int panning;
    int effects_displayed;
} track_t;

typedef struct
{
    char name[MAX_LEN_TUNE_NAME];
    char author[MAX_LEN_AUTHOR];
    int sequence_length;
    int *sequence;
    int sequence_capacity;
    int restart_position;
    int num_tracks;
    track_t *tracks;
    uint32_t track_capacity;
    int num_patterns;
    pattern_t *patterns;
    int pattern_capacity;
    int sample_slots;
    sample_t *samples;
    int sample_capacity;
    instrument_t instruments[NUM_INSTRUMENT_SLOTS];
    int initial_ticks_per_event;
    int lines_per_beat;
    int initial_bpm;
    tempo_t *tempo_lookup;
    float master_gain;
    uint16_t default_pattern_length;
    interpolation_type_t interpolation_type;
    volume_mapping_type_t volume_mapping_type;
    bool relative_pitch_bend;
} module_t;

module_t *module_create(int num_tracks, int sequence_len, int num_patterns, int num_samples);

bool module_init(module_t *module, int default_pattern_length, int lines_per_beat, int beats_per_minute);

tempo_t module_get_initial_tempo(const module_t *module);

bool module_set_sequence(module_t *module, const int *new_sequence, int new_sequence_len);

bool module_create_pattern(module_t *module, int pattern_no, int num_lines);

void module_delete_pattern(module_t *module, int pattern_no);

bool module_set_pattern_length(const module_t *module, int pattern_no, int new_length);

void module_get_info(module_t *module, ui_module_info_t *module_info);

void module_get_instrument_info(const module_t *module, int instrument_index, ui_instrument_info_t *instrument_info);

void module_set_instrument(module_t *module, int instrument_index, instrument_t instrument_update);

bool module_link_sample(module_t *module, const float *sample_data, int sample_length, float sample_rate, int *sample_index, sample_t *linked_sample);

bool module_set_sample(module_t *module, const float *sample_data, int sample_length, float sample_rate, uint8_t base_note, int8_t finetune, int sample_index);

void module_set_name(module_t *module, const char *name);

void module_set_author(module_t *module, const char *author);

void module_set_default_pattern_length(module_t *module, uint16_t default_pattern_length);

bool module_adjust_track_capacity(module_t *module, uint32_t new_track_capacity);

void module_set_num_tracks(module_t *module, uint32_t num_tracks, bool init_new_tracks);

void module_toggle_mute_state(const module_t *module, int track);

void module_set_effects_displayed(const module_t *module, int track, int effects_displayed);

void module_set_lines_per_beat(module_t *module, uint8_t lines_per_beat);

void module_set_initial_bpm(module_t *module, uint8_t beats_per_minute);

void module_set_initial_panning(module_t *module, uint8_t track, uint8_t panning);

void module_destroy(module_t *module);

#endif //ARCTRACKER_MODULE_H
