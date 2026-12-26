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

#ifndef ARCTRACKER_PLAY_MOD_H
#define ARCTRACKER_PLAY_MOD_H

#include "module.h"
#include "player_cmd_queue.h"
#include "sequencer.h"
#include "tick_scheduler.h"
#include "audio_generator/sample_player.h"
#include "audio_out/audio_out.h"
#include "audio_spatialiser/panner.h"
#include "ui/player_event_queue.h"
#include "audio_generator/playback_policy.h"
#include "midi/midi_cmd_queue.h"

typedef struct {
    event_t *events;
    int num_tracks;
    int sequence_pos;
    int pattern_pos;
    bool row_advanced;
    bool pattern_entered;
} frame_t;

typedef struct {
    bool looping;
    bool defined;
    int start;
    int counter;
} pt_loop_state_t; // Does this belong here?

typedef struct {
    uint8_t tone_portamento_speed;
    uint8_t vibrato_speed;
    uint8_t vibrato_depth;
    uint8_t tremolo_speed;
    uint8_t tremolo_depth;
    uint8_t sample_slice;
} effect_memory_t;

typedef struct {
    effect_memory_t effect_memory;
    pt_waveform_t vibrato_waveform;
    bool vibrato_retrigger;
    pt_waveform_t tremolo_waveform;
    bool tremolo_retrigger;
    bool glissando;
    int arpeggio_speed;
} track_command_state_t;

typedef struct {
    bool assigned;
    int transpose;
    uint8_t default_volume;
    player_sample_slice_t sample_slices[256];
    player_sample_t sample;
} player_instrument_t;

typedef struct {
    bool scheduled;
    uint8_t delay;
    int note;
    const player_instrument_t *instrument;
    uint8_t slice;
    event_t *event;
} scheduled_note_t;

typedef struct {
    int track_no;
    int instrument_no;
    int current_note;
    scheduled_note_t scheduler;
    track_command_state_t command_state;
    sampler_state_t sampler_state[2];
    panner_state_t panner;
    int active_sampler;
    audio_channel_t *audio_channel;
} player_track_t;

typedef struct {
    sequence_t sequence;
    tick_scheduler_t tick_scheduler;
} player_restore_state_t;

typedef struct {
    uint64_t frames_unfilled;
    bool song_ended;
} player_render_audio_result_t;

typedef struct player {
    bool initialised;
    bool playing;
    float master_gain;
    int current_bpm;
    audio_channel_t *audio_channels;
    player_track_t *tracks;
    module_t *module;
    playback_policy_t playback_policy;
    gain_curves_t *gain_curves;
    sequence_t sequence;
    pt_loop_state_t loop_state;
    player_instrument_t instruments[NUM_INSTRUMENT_SLOTS + 1];
    double fine_tuning[256];
    tick_scheduler_t tick_scheduler;
    audio_out_t audio_out;
    frame_t current_frame;
    player_command_queue_t *command_queue;
    midi_command_queue_t *midi_queue;
    player_event_queue_t *player_event_queue;
    const char *error_message;
} player_t;

player_t *player_create(void);

bool player_init(player_t *player, module_t *module, player_event_queue_t *player_event_queue, midi_command_queue_t *midi_queue, double sample_rate);

player_render_audio_result_t player_render_audio(player_t *player, float *output_buffer, unsigned long frames_requested, bool halt_at_sequence_end);

bool player_queue_command(const player_t *, player_command_t);

void player_sequence_changed(player_t *, const module_t *);

void player_instrument_changed(player_t *, int instrument_no);

void player_playback_policy_changed(player_t *);

player_restore_state_t player_get_restore_state(const player_t *);

void player_restore_state(player_t *player, player_restore_state_t state);

void player_set_sample_rate(player_t *player, double sample_rate);

void player_destroy(player_t *);

void player_get_and_reset_peaks(player_t *player, float *peak_l, float *peak_r);

void player_initial_bpm_changed(player_t *player);

void player_initial_track_panning_changed(player_t *player, uint8_t track);

void player_set_bpm(player_t *player, uint8_t beats_per_minute);

#endif //ARCTRACKER_PLAY_MOD_H
