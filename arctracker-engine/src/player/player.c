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

#include <stdio.h>
#include "player.h"
#include <assert.h>
#include <math.h>
#include "sequencer.h"
#include "commands.h"
#include "lfo.h"
#include "period.h"
#include "memory/heap.h"
#include "messages.h"
#include "audio_generator/sample_player.h"
#include "audio_spatialiser/panner.h"
#include "io/error.h"

static const int NULL_INSTRUMENT_INDEX = NUM_INSTRUMENT_SLOTS;

static void synchronise_instrument(player_t *, int);
static void initialise_playback_policy(player_t *player);
static void synchronise_playback_policy(player_t *player);
static void synchronise_track_panning(player_t *player, uint8_t track);
static void silence_all_audio(player_t *player);
static void init_null_instrument(player_t *);
static void calculate_fine_tuning(player_t *);
static void player_update_instruments(player_t *);
static void process_midi_commands(player_t *player);
static void process_midi_command(player_t *player, midi_command_t command);
static void process_player_commands(player_t *player);
static void process_player_command(player_t *player, player_command_t command);
static void process_toggle_play_command(player_t *player);
static void process_seek_command(player_t *player, seek_command_t data);
static void process_midi_note_on_command(const player_t *player, midi_note_on_command_t data);
static void process_keyboard_note_on_command(const player_t *player, midi_note_on_command_t data);
static void process_note_off_command(const player_t *player, midi_note_off_command_t data);
static const player_instrument_t *get_player_instrument(const player_t *, int);
static void process_toggle_loop_command(player_t *player);
static void process_set_master_gain_command(player_t *player, master_gain_command_t data);
static void process_track_mute_state_changed_command(const player_t *player, track_mute_command_t data);
static void process_pattern_length_changed_command(player_t *player, const pattern_length_changed_command_t data);
static void set_current_frame(player_t *, bool, bool);
static void define_implicit_loop_start(player_t *);
static void player_tick(player_t *player, uint64_t);
static bool player_step(player_t *player);
static audio_channel_t *initialise_audio_channels(const module_t *, const gain_curves_t *);
static player_track_t *initialise_tracks(int, audio_channel_t *);
static void initialise_spatialisers(const player_t *player);
static event_t *get_events(const player_t *);
static void action_scheduled_note_ons(const player_t *);
static void note_on(int, const player_instrument_t *, uint8_t, player_track_t *, const event_t *, const playback_policy_t *);
static audio_generator_t init_audio_generator(int, player_track_t *track, const player_instrument_t *, uint8_t, const playback_policy_t *);
static sampler_state_t *get_available_sample_player(player_track_t *);
static void clear_scheduled_notes(const player_t *);
static void note_off(audio_channel_t *);
static void on_new_pattern_line(player_t *);
static void on_new_event(const player_t *, event_t *, player_track_t *);
static void tick_audio_dsps(const player_t *, int, int, uint64_t);
static void player_start(player_t *);
static void player_stop(player_t *);
static void player_seek(player_t *, int, int);
static void clear_loop_state(player_t *);
static player_event_t create_user_midi_event(int note);

player_t *player_create(void)
{
    player_t *player = allocate_array(PLAYER, 1, sizeof(player_t));
    if (player != NULL) player->initialised = false;
    return player;
}

bool player_init(player_t *player, module_t *module, player_event_queue_t *player_event_queue, midi_command_queue_t *midi_queue, const double sample_rate)
{
    if (player == NULL)
    {
        return false;
    }
    player->module = module;
    player->playing = false;
    player->player_event_queue = player_event_queue;
    player->master_gain = module->master_gain;
    player->current_bpm = module->initial_bpm;
    const tempo_t initial_tempo = module_get_initial_tempo(module);
    player->tick_scheduler = tick_scheduler_create(initial_tempo, sample_rate);
    player->sequence = sequencer_initialise(module);
    player->command_queue = command_queue_init();
    if (player->command_queue == NULL)
    {
        return false;
    }
    player->midi_queue = midi_queue;
    player->gain_curves = allocate_array(PLAYER, 1, sizeof(gain_curves_t));
    if (player->gain_curves == NULL)
    {
        return false;
    }
    gainer_init_curves(player->gain_curves);
    player->audio_channels = initialise_audio_channels(player->module, player->gain_curves);
    if (player->audio_channels == NULL)
    {
        return false;
    }
    player->tracks = initialise_tracks(player->module->num_tracks, player->audio_channels);
    if (player->tracks == NULL)
    {
        return false;
    }
    initialise_spatialisers(player);
    initialise_playback_policy(player);
    const bool audio_init_result = initialise_audio(&player->audio_out, module->num_tracks, sample_rate, player->master_gain);
    if (!audio_init_result)
    {
        error_with_detail(AUDIO_INIT_FAILED, get_error_message());
        return false;
    }
    tick_scheduler_restart(&player->tick_scheduler);
    set_current_frame(player, true, true);
    init_null_instrument(player);
    calculate_fine_tuning(player);
    player_update_instruments(player);
    define_implicit_loop_start(player);
    lfo_init_waveforms();
    player->initialised = true;
    return true;
}

player_render_audio_result_t player_render_audio(player_t *player, float *output_buffer, const unsigned long frames_requested, const bool halt_at_sequence_end)
{
    assert(player->initialised);
    unsigned long frames_unwritten = frames_requested;
    audio_accumulator_t *audio_accumulator = &player->tick_scheduler.audio_accumulator;
    unsigned long frames_until_next_tick = player->audio_out.frames_until_next_tick;
    unsigned long buffer_offset = 0;
    //
    // MIDI commands are processed here because we want to service them as quickly as is feasible.
    //
    process_midi_commands(player);
    while (!(halt_at_sequence_end && player->sequence.jumped_back) && frames_unwritten > 0)
    {
        const unsigned long frames_to_write = frames_unwritten > frames_until_next_tick ? frames_until_next_tick : frames_unwritten;
        if (frames_to_write > 0)
        {
            assert(buffer_offset + frames_to_write * 2 <= frames_requested * 2);
            write_audio_data(&player->audio_out, player->audio_channels, frames_to_write, output_buffer + buffer_offset);
            frames_until_next_tick -= frames_to_write;
            frames_unwritten -= frames_to_write;
            buffer_offset += frames_to_write * 2;
        }
        if (frames_until_next_tick == 0)
        {
            frames_until_next_tick = tick_scheduler_samples_next_tick(audio_accumulator);
            player_tick(player, frames_until_next_tick);
        }
    }
    player->audio_out.frames_until_next_tick = (unsigned long) frames_until_next_tick;
    return (player_render_audio_result_t) {
        .song_ended = player->sequence.jumped_back,
        .frames_unfilled = frames_unwritten,
    };
}

bool player_queue_command(const player_t *player, const player_command_t command)
{
    return command_queue_add(player->command_queue, command);
}

void player_sequence_changed(player_t *player, const module_t *module)
{
    player->sequence = sequencer_reinitialise(module, &player->sequence);
}

void player_instrument_changed(player_t *player, const int instrument_no)
{
    const player_command_t command = (player_command_t) {
        .cmd_type = INSTRUMENT_UPDATED,
        .data.instrument_updated = (instrument_updated_command_t) {
            .instrument_no = instrument_no,
        },
    };
    player_queue_command(player, command);
}

void player_playback_policy_changed(player_t *player)
{
    player_queue_command(player, (player_command_t) {
        .cmd_type = PLAYBACK_POLICY_UPDATED,
    });
}

player_restore_state_t player_get_restore_state(const player_t *player)
{
    return (player_restore_state_t) {
        .sequence = player->sequence,
        .tick_scheduler = player->tick_scheduler,
    };
}

void player_restore_state(player_t *player, const player_restore_state_t state)
{
    player->sequence = state.sequence;
    player->tick_scheduler = state.tick_scheduler;
    tick_scheduler_set_sample_rate(&player->tick_scheduler, player->audio_out.sample_rate);
}

void player_set_sample_rate(player_t *player, const double sample_rate)
{
    if (player->audio_out.sample_rate == sample_rate)
    {
        return;
    }
    silence_all_audio(player);
    tick_scheduler_set_sample_rate(&player->tick_scheduler, sample_rate);
    player->audio_out.sample_rate = sample_rate;
    player_update_instruments(player);
}

void player_destroy(player_t *player)
{
    command_queue_destroy(player->command_queue);
    destroy_audio_resources(&player->audio_out);
    deallocate(PLAYER, player->gain_curves);
    deallocate(PLAYER, player->audio_channels);
    deallocate(PLAYER, player->tracks);
    deallocate(PLAYER, player);
}

void player_get_and_reset_peaks(player_t *player, float *peak_l, float *peak_r)
{
    const unsigned l = atomic_exchange_explicit(&player->audio_out.peak_l, 0, memory_order_relaxed);
    const unsigned r = atomic_exchange_explicit(&player->audio_out.peak_r, 0, memory_order_relaxed);
    *peak_l = (float) l / 65535.0f;
    *peak_r = (float) r / 65535.0f;
}

void player_initial_bpm_changed(player_t *player)
{
    player_queue_command(player, (player_command_t) {
        .cmd_type = INITIAL_BPM_CHANGED,
    });
}

void player_initial_track_panning_changed(player_t *player, const uint8_t track)
{
    player_queue_command(player, (player_command_t) {
        .cmd_type = INITIAL_PANNING_CHANGED,
        .data = (player_command_data_t) {
            .track_panning = (track_panning_command_t) {
                .track = track,
            },
        },
    });
}

void player_set_bpm(player_t *player, const uint8_t beats_per_minute)
{
    if (player->module->lines_per_beat == 0)
    {
        // BPM tempo requires lines per beat to be defined.
        return;
    }
    player->current_bpm = beats_per_minute;
    if (beats_per_minute > 0)
    {
        const tempo_t tempo = player->module->tempo_lookup[beats_per_minute];
        tick_scheduler_set_tempo(&player->tick_scheduler, tempo);
    }
}

static void synchronise_instrument(player_t *player, const int instrument_index)
{
    const module_t *module = player->module;
    const instrument_t instrument = module->instruments[instrument_index];
    const sample_t sample = module->samples[instrument.sample_index];
    if (!instrument.assigned || note_out_of_range(sample.base_note))
    {
        player->instruments[instrument_index].assigned = false;
        return;
    }
    const float base_period = period_for_note(sample.base_note, 1.0f);
    const float output_rate = (float) player->audio_out.sample_rate;
    const float phase_increment_per_period = base_period * sample.sample_rate / output_rate;
    player->instruments[instrument_index] = (player_instrument_t) {
        .assigned = true,
        .transpose = instrument.transpose,
        .default_volume = instrument.default_volume,
        .sample = (player_sample_t) {
            .phase_increment_per_period = phase_increment_per_period,
            .fine_tuning = player->fine_tuning[128 + sample.finetune],
            .sample_length = sample.sample_length,
            .sample_repeats = instrument.repeats,
            .repeat_start = instrument.repeat_offset,
            .repeat_length = instrument.repeat_length,
            .sample_data = sample.sample_data,
        },
    };
    for (int slice_index = 0; slice_index < NUM_SAMPLE_SLICES; slice_index++)
    {
        const sample_slice_t slice = module->instruments[instrument_index].sample_slices[slice_index];
        player->instruments[instrument_index].sample_slices[slice_index] = (player_sample_slice_t) {
            .offset = slice.offset,
            .length = slice.length,
        };
    }
}

static void initialise_playback_policy(player_t *player)
{
    const module_t *module = player->module;
    player->playback_policy = (playback_policy_t) {
        .initialised = true,
        .relative_pitch_bend = module->relative_pitch_bend,
        .interpolation_type = module->interpolation_type,
        .volume_mapping = module->volume_mapping_type,
    };
}

static void synchronise_playback_policy(player_t *player)
{
    const module_t *module = player->module;
    player->playback_policy = (playback_policy_t) {
        .initialised = true,
        .relative_pitch_bend = module->relative_pitch_bend,
        .interpolation_type = module->interpolation_type,
    };
    for (int track = 0; track < player->module->num_tracks; track++)
    {
        gainer_state_t *gainer_state = &player->tracks[track].audio_channel->gainer_state;
        gainer_set_volume_mapping(gainer_state, module->volume_mapping_type);
    }
}

static void synchronise_track_panning(player_t *player, const uint8_t track)
{
    const uint8_t panning = (uint8_t) player->module->tracks[track].panning;
    audio_spatialiser_t *spatialiser = &player->tracks[track].audio_channel->audio_spatialiser;
    spatialiser->set_amount(&spatialiser->state, panning);
}

static void silence_all_audio(player_t *player)
{
    for (int track = 0; track < player->module->num_tracks; track++)
    {
        audio_channel_t *channel = player->tracks[track].audio_channel;
        audio_channel_silence(channel);
    }
}

static void init_null_instrument(player_t *player)
{
    player->instruments[NULL_INSTRUMENT_INDEX] = (player_instrument_t) {0};
}

static void calculate_fine_tuning(player_t *player)
{
    for (int finetune = -128; finetune <= 127; finetune++)
    {
        player->fine_tuning[finetune + 128] = pow(2.0, -(double) finetune / (16.0 * 96.0));
    }
}

static void player_update_instruments(player_t *player)
{
    for (int instrument_index = 0; instrument_index < NUM_INSTRUMENT_SLOTS; instrument_index++)
    {
        synchronise_instrument(player, instrument_index);
    }
}

static void process_midi_command(player_t *player, const midi_command_t command)
{
    switch (command.cmd_type)
    {
        case NOTE_ON:
            if (command.data.note_on.is_keyboard) process_keyboard_note_on_command(player, command.data.note_on);
            else process_midi_note_on_command(player, command.data.note_on);
            break;
        case NOTE_OFF:
            process_note_off_command(player, command.data.note_off);
            break;
    }
}

static void process_midi_commands(player_t *player)
{
    if (player->midi_queue == NULL)
    {
        // If the MIDI subsystem failed to initialise, don't make the player unusable.
        return;
    }
    midi_command_t command;
    while (midi_queue_read(player->midi_queue, &command))
    {
        process_midi_command(player, command);
    }
}

static void process_player_commands(player_t *player)
{
    player_command_t command;
    while (command_queue_read(player->command_queue, &command))
    {
        process_player_command(player, command);
    }
}

static void process_player_command(player_t *player, const player_command_t command)
{
    switch (command.cmd_type)
    {
        case TOGGLE_PLAY:
            process_toggle_play_command(player);
            break;
        case SEEK:
            process_seek_command(player, command.data.seek);
            break;
        case TOGGLE_LOOP:
            process_toggle_loop_command(player);
            break;
        case SET_MASTER_GAIN:
            process_set_master_gain_command(player, command.data.master_gain);
            break;
        case TRACK_MUTE_STATE_CHANGED:
            process_track_mute_state_changed_command(player, command.data.track_mute);
            break;
        case PATTERN_LENGTH_CHANGED:
            process_pattern_length_changed_command(player, command.data.pattern_length_changed);
            break;
        case INSTRUMENT_UPDATED:
            synchronise_instrument(player, command.data.instrument_updated.instrument_no);
            break;
        case PLAYBACK_POLICY_UPDATED:
            synchronise_playback_policy(player);
            break;
        case INITIAL_BPM_CHANGED:
            player_set_bpm(player, (uint8_t) player->module->initial_bpm);
            break;
        case INITIAL_PANNING_CHANGED:
            synchronise_track_panning(player, command.data.track_panning.track);
            break;
        case SILENCE_ALL_AUDIO:
            silence_all_audio(player);
            break;
        default:
            break;
    }
}

static void process_toggle_play_command(player_t *player)
{
    if (player->playing) player_stop(player);
    else player_start(player);
}

static void process_seek_command(player_t *player, const seek_command_t data)
{
    player_seek(player, data.new_sequence_pos, data.new_pattern_pos);
}

static void process_midi_note_on_command(const player_t *player, const midi_note_on_command_t data)
{
    if (data.track < 0 || data.track >= player->module->num_tracks)
    {
        return;
    }
    event_queue_add(player->player_event_queue, create_user_midi_event(data.note));
    player_track_t *track = &player->tracks[data.track];
    audio_channel_t *channel = track->audio_channel;
    const instrument_t instrument = player->module->instruments[data.instrument_no];
    if (!instrument.assigned)
    {
        note_off(channel);
        return;
    }
    note_on(data.note, get_player_instrument(player, data.instrument_no), 0, track, NULL, &player->playback_policy);
}

static void process_keyboard_note_on_command(const player_t *player, const midi_note_on_command_t data)
{
    if (data.track < 0 || data.track >= player->module->num_tracks)
    {
        return;
    }
    player_track_t *track = &player->tracks[data.track];
    audio_channel_t *channel = track->audio_channel;
    const instrument_t instrument = player->module->instruments[data.instrument_no];
    if (!instrument.assigned)
    {
        note_off(channel);
        return;
    }
    note_on(data.note, get_player_instrument(player, data.instrument_no), 0, track, NULL, &player->playback_policy);
}

static void process_note_off_command(const player_t *player, const midi_note_off_command_t data)
{
    if (data.track < 0 || data.track >= player->module->num_tracks)
    {
        return;
    }
    audio_channel_t *channel = player->tracks[data.track].audio_channel;
    const instrument_t instrument = player->module->instruments[data.instrument_no];
    if (instrument.assigned && instrument.repeats)
    {
        note_off(channel);
    }
}

static const player_instrument_t *get_player_instrument(const player_t *player, const int instrument_no)
{
    if (instrument_no >= 0 && instrument_no < NUM_INSTRUMENT_SLOTS)
    {
        return &player->instruments[instrument_no];
    }
    return &player->instruments[NULL_INSTRUMENT_INDEX];
}

static void process_toggle_loop_command(player_t *player)
{
    if (player->sequence.looping_state.looping) sequencer_clear_loop(&player->sequence);
    else sequencer_set_whole_pattern_loop(&player->sequence);
}

static void process_set_master_gain_command(player_t *player, const master_gain_command_t data)
{
    player->audio_out.master_gain = data.master_gain;
    player->module->master_gain = data.master_gain;
}

static void process_track_mute_state_changed_command(const player_t *player, const track_mute_command_t data)
{
    const int track = data.track;
    if (track < 0 || track >= player->module->num_tracks)
    {
        return;
    }
    const bool new_state = player->module->tracks[track].muted;
    audio_channel_t *channel = player->tracks[track].audio_channel;
    channel->muted = new_state;
}

static void process_pattern_length_changed_command(player_t *player, const pattern_length_changed_command_t data)
{
    const int current_pattern = player->sequence.sequence[player->sequence.sequence_index];
    if (current_pattern == data.pattern_no && player->sequence.looping_state.looping)
    {
        if (player->sequence.looping_state.commanded_by_ui)
            sequencer_set_whole_pattern_loop(&player->sequence); // To reset the loop end.
        else
            sequencer_clear_loop(&player->sequence);
    }
}

static audio_channel_t *initialise_audio_channels(const module_t *module, const gain_curves_t *gain_curves)
{
    audio_channel_t *channels = allocate_array(PLAYER, module->num_tracks, sizeof(audio_channel_t));
    if (channels == NULL)
    {
        return NULL;
    }
    const gainer_state_t gainer_state = gainer_init(gain_curves, module->volume_mapping_type);
    for (int channel = 0; channel < module->num_tracks; channel++)
    {
        audio_channel_silence(&channels[channel]);
        channels[channel].muted = module->tracks[channel].muted;
        channels[channel].gain = 1.0f;
        channels[channel].gainer_state = gainer_state;
    }
    return channels;
}

static player_track_t *initialise_tracks(const int num_tracks, audio_channel_t *audio_channels)
{
    player_track_t *tracks = allocate_array(PLAYER, num_tracks, sizeof(player_track_t));
    if (tracks == NULL)
    {
        return NULL;
    }
    for (int track = 0; track < num_tracks; track++)
    {
        tracks[track].track_no = track;
        tracks[track].audio_channel = &audio_channels[track];
        tracks[track].command_state.arpeggio_speed = 1;
        tracks[track].scheduler.scheduled = false;
    }
    return tracks;
}

static void initialise_spatialisers(const player_t *player)
{
    for (int track = 0; track < player->module->num_tracks; track++)
    {
        audio_channel_t *audio_channel = player->tracks[track].audio_channel;
        audio_channel->audio_spatialiser = init_panner(&player->tracks[track].panner, (uint8_t) player->module->tracks[track].panning);
    }
}

static void set_current_frame(player_t *player, const bool row_advanced, const bool pattern_entered)
{
    player->current_frame.events = get_events(player);
    player->current_frame.row_advanced = row_advanced;
    player->current_frame.pattern_entered = pattern_entered;
    player->current_frame.sequence_pos = player->sequence.sequence_index;
    player->current_frame.pattern_pos = player->sequence.pattern_index;
    player->current_frame.num_tracks = player->module->num_tracks;
}

static void define_implicit_loop_start(player_t *player)
{
    player->loop_state.start = player->current_frame.pattern_pos;
    player->loop_state.defined = true;
    player->loop_state.counter = 0;
    player->loop_state.looping = false;
}

static void player_tick(player_t *player, const uint64_t frames_until_next_tick)
{
    process_player_commands(player);
    if (player->playing)
    {
        if (player_step(player))
        {
            on_new_pattern_line(player);
        }
        action_scheduled_note_ons(player);
        event_scheduler_t *event_scheduler = &player->tick_scheduler.event_scheduler;
        const int ticks = event_scheduler->ticks;
        const int ticks_per_event = event_scheduler->ticks_per_event;
        tick_audio_dsps(player, ticks, ticks_per_event, frames_until_next_tick);
        tick_scheduler_advance_tick(event_scheduler);
    }
}

static bool player_step(player_t *player)
{
    bool row_advanced = false;
    bool pattern_entered = false;
    if (tick_scheduler_is_new_event(&player->tick_scheduler.event_scheduler))
    {
        row_advanced = true;
        sequencer_advance(&player->sequence, &pattern_entered);
    }
    else if (tick_scheduler_just_started(&player->tick_scheduler.event_scheduler))
    {
        row_advanced = true;
    }
    set_current_frame(player, row_advanced, pattern_entered);
    return row_advanced;
}

static event_t *get_events(const player_t *player)
{
    const int track_capacity = (int) player->module->track_capacity;
    const sequence_t *sequence = &player->sequence;
    const int pattern_no = sequence->sequence[sequence->sequence_index];
    const pattern_t pattern = player->module->patterns[pattern_no];
    return pattern.events + sequence->pattern_index * track_capacity;
}

static void on_new_pattern_line(player_t *player)
{
    clear_scheduled_notes(player);
    if (player->current_frame.pattern_entered)
    {
        define_implicit_loop_start(player);
    }
    process_global_event_commands(player->current_frame.events, player->module->num_tracks, player);
    for (int track = 0; track < player->module->num_tracks; track++)
    {
        on_new_event(player, &player->current_frame.events[track], &player->tracks[track]);
    }
}

static void on_new_event(const player_t *player, event_t *event, player_track_t *track)
{
    const bool instrument_changed = event->instrument_no > 0 && event->instrument_no != track->instrument_no;
    if (instrument_changed)
    {
        track->instrument_no = event->instrument_no;
    }
    const player_instrument_t *instrument = get_player_instrument(player, track->instrument_no - 1);
    if (event->note)
    {
        const int note = event->note - 1;
        if (!instrument_changed && is_tone_portamento(event))
        {
            audio_channel_t *channel = track->audio_channel;
            audio_generator_t *audio_generator = &channel->audio_generator;
            audio_generator->set_tone_portamento_target(&audio_generator->state, note + instrument->transpose);
        }
        else
        {
            track->scheduler = (scheduled_note_t) {
                .scheduled = true,
                .delay = get_note_delay(event),
                .slice = get_sample_slice(event, &track->command_state.effect_memory),
                .instrument = instrument,
                .note = note,
                .event = event,
            };
        }
    }
    else if (event->instrument_no && instrument->assigned)
    {
        gainer_state_t *gainer_state = &track->audio_channel->gainer_state;
        gainer_set_volume(gainer_state, instrument->default_volume);
    }
    if (!track->scheduler.scheduled)
    {
        // If a note has been scheduled then the track commands will be applied when the note-on happens.
        process_track_event_commands(event, instrument, track);
    }
    update_effect_memories(event, &track->command_state.effect_memory);
}

static void tick_audio_dsps(const player_t *player, const int ticks, const int ticks_per_event, const uint64_t frames_until_next_tick)
{
    for (int track_no = 0; track_no < player->module->num_tracks; track_no++)
    {
        audio_channel_t *channel = player->tracks[track_no].audio_channel;
        audio_generator_t *audio_generator = &channel->audio_generator;
        audio_spatialiser_t *spatialiser = &channel->audio_spatialiser;
        audio_generator->tick(&audio_generator->state, ticks, ticks_per_event);
        spatialiser->tick(&spatialiser->state, ticks, ticks_per_event);
        gainer_tick(&channel->gainer_state, ticks, (unsigned long) frames_until_next_tick);
    }
}

static void action_scheduled_note_ons(const player_t *player)
{
    for (int track = 0; track < player->module->num_tracks; track++)
    {
        scheduled_note_t *s = &player->tracks[track].scheduler;
        if (s->scheduled && s->delay == player->tick_scheduler.event_scheduler.ticks)
        {
            note_on(s->note, s->instrument, s->slice, &player->tracks[track], s->event, &player->playback_policy);
            player->tracks[track].current_note = s->note;
            s->scheduled = false;
        }
    }
}

static void note_on(const int note, const player_instrument_t *instrument, const uint8_t slice_index, player_track_t *track, const event_t *event, const playback_policy_t *playback_policy)
{
    const bool is_midi_event = event == NULL;
    if (is_midi_event || event->instrument_no)
    {
        gainer_midi_note_on(&track->audio_channel->gainer_state, instrument->default_volume);
    }
    track->audio_channel->audio_generator = init_audio_generator(note, track, instrument, slice_index, playback_policy);
    if (!is_midi_event)
    {
        process_track_event_commands(event, instrument, track);
    }
}

static audio_generator_t init_audio_generator(const int note, player_track_t *track, const player_instrument_t *instrument, const uint8_t slice_index, const playback_policy_t *playback_policy)
{
    if (!instrument->assigned)
    {
        return null_audio_generator();
    }
    //
    // When we introduce different instrument types, this is where we will distinguish between them and return the
    // appropriate audio generator.
    //
    const int note_to_play = note + instrument->transpose;
    const player_sample_t *sample = &instrument->sample;
    const player_sample_slice_t slice = instrument->sample_slices[slice_index];
    sampler_state_t *sampler_state = get_available_sample_player(track);
    return sampler_init(note_to_play, sample, slice, playback_policy, sampler_state);
}

static sampler_state_t *get_available_sample_player(player_track_t *track)
{
    track->active_sampler = track->active_sampler == 0 ? 1 : 0;
    return &track->sampler_state[track->active_sampler];
}

static void clear_scheduled_notes(const player_t *player)
{
    for (int track = 0; track < player->module->num_tracks; track++)
    {
        player->tracks[track].scheduler.scheduled = false;
    }
}

static void note_off(audio_channel_t *channel)
{
    audio_channel_silence(channel);
}

static void player_stop(player_t *player)
{
    player->playing = false;
    for (int track = 0; track < player->module->num_tracks; track++)
    {
        audio_channel_silence(player->tracks[track].audio_channel);
    }
}

static void player_start(player_t *player)
{
    player->playing = true;
    player->sequence.jumped_back = false;
    tick_scheduler_restart(&player->tick_scheduler);
    clear_loop_state(player);
    sequencer_clear_pattern_break(&player->sequence);
    sequencer_clear_sequence_jump(&player->sequence);
    if (player->sequence.looping_state.looping && !player->sequence.looping_state.commanded_by_ui)
    {
        sequencer_clear_loop(&player->sequence);
    }
}

static void player_seek(player_t *player, const int new_sequence_pos, const int new_pattern_pos)
{
    const bool pattern_entered = new_sequence_pos != player->current_frame.sequence_pos;
    sequencer_seek(&player->sequence, new_sequence_pos, new_pattern_pos);
    set_current_frame(player, true, pattern_entered);
    if (pattern_entered)
    {
        sequencer_clear_loop(&player->sequence);
    }
}

static void clear_loop_state(player_t *player)
{
    player->loop_state.looping = false;
}

static player_event_t create_user_midi_event(const int note)
{
    return (player_event_t) {
        .type = USER_MIDI_NOTE_ON,
        .data = (player_event_data_t) {
            .midi_note = (player_midi_note_event_t) {
                .midi_note = note,
            }
        }
    };
}
