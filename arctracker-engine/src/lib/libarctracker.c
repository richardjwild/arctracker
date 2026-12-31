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

#include <stddef.h>
#include "concurrency/threads.h"
#include "libarctracker.h"
#include <assert.h>
#include "arctracker.h"
#include "messages.h"
#include "player/player.h"
#include "portaudio/portaudio_api.h"
#include "io/error.h"
#include "loader/loader.h"
#include "memory/heap.h"
#include "memory/bits.h"
#include "editor/editor.h"
#include "loader/format_arctm.h"
#include "loader/format_dskt.h"
#include "loader/format_mod.h"
#include "loader/format_musx.h"
#include "midi/midi.h"
#include "player/period.h"

static const api_result_t SUCCESS = {
    .success = true,
    .error_message = {0},
};

static arctracker_t *arctracker_create(void);
static int portaudio_callback(const void *, void *, unsigned long, const PaStreamCallbackTimeInfo *, PaStreamCallbackFlags, void *);
static void get_player_transport_state(const playback_audio_subsystem_t *playback, module_t *module, ui_transport_state_t *transport_state);
static void copy_pattern_line(ui_pattern_event_t *line_buffer, event_t *events, int requested_tracks, int module_tracks);
static void to_ui_event(ui_pattern_event_t *event_buffer, event_t *event);
static void to_internal_event(event_t *event_buffer, const ui_pattern_event_t *event);
static void run_export(void *arg);
static void remove_module(arctracker_t *);
static api_result_t failure(char *);

api_result_t arctracker_init(arctracker_init_result_t *handles)
{
    if (handles == NULL)
        return failure(BAD_BUFFER);
    arctracker_t *arctracker = arctracker_create();
    if (arctracker == NULL)
        return failure(ARCTRACKER_INIT_FAILED);
    midi_subsystem_t *midi = midi_initialise(arctracker->midi_queue);
    // MIDI subsystem failure will be tolerated.
    periods_init(PERIOD_MAX);
    handles->arctracker_handle = arctracker;
    handles->midi_handle = midi;
    return SUCCESS;
}

static arctracker_t *arctracker_create(void)
{
    arctracker_t *arctracker = allocate_array(MAIN, 1, sizeof(arctracker_t));
    if (arctracker == NULL)
        return NULL;
    arctracker->module = NULL;
    arctracker->playback.player = NULL;
    arctracker->export.player = NULL;
    arctracker->playback.stream_started = false;
    arctracker->export.thread_active = false;
    arctracker->export_state = IDLE,
    arctracker->playback.event_queue = event_queue_init();
    arctracker->export.event_queue = event_queue_init();
    arctracker->midi_queue = midi_queue_init();
    if (arctracker->playback.event_queue == NULL || arctracker->export.event_queue == NULL || arctracker->midi_queue == NULL)
    {
        arctracker_destroy(arctracker);
        return NULL;
    }
    arctracker->portaudio_initialised = start_portaudio();
    if (!arctracker->portaudio_initialised)
    {
        fprintf(stderr, "%s\n", get_error_message());
        clear_error_state();
    }
    return arctracker;
}

api_result_t arctracker_get_available_output_count(arctracker_t *handle, int *available_output_count)
{
    *available_output_count = 0;
    if (handle == NULL)
        return failure(BAD_ARCTRACKER_HANDLE);
    if (!handle->portaudio_initialised)
        return failure(AUDIO_SYSTEM_NOT_INITIALISED);
    *available_output_count = get_available_output_count();
    return SUCCESS;
}

api_result_t arctracker_get_available_outputs(arctracker_t *handle, ui_audio_device_info_t *output_devices, const int requested_outputs)
{
    if (handle == NULL)
        return failure(BAD_ARCTRACKER_HANDLE);
    if (!handle->portaudio_initialised)
        return failure(AUDIO_SYSTEM_NOT_INITIALISED);
    audio_device_info_t *devices = allocate_array(MAIN, requested_outputs, sizeof(audio_device_info_t));
    if (devices == NULL)
        return failure(MEMORY_ALLOCATION_FAILED);
    api_result_t result;
    if (!get_available_outputs(devices, requested_outputs))
        result = failure(FAILED_TO_GET_AVAILABLE_OUTPUTS);
    else
    {
        for (int i = 0; i < requested_outputs; i++)
        {
            output_devices[i].device_index = devices[i].device_index;
            snprintf(output_devices[i].name, sizeof(output_devices[i].name), "%s", devices[i].name);
            snprintf(output_devices[i].host_api_name, sizeof(output_devices[i].name), "%s", devices[i].host_api_name);
        }
        result = SUCCESS;
    }
    deallocate(MAIN, devices);
    return result;
}

api_result_t arctracker_use_output(arctracker_t *handle, const int device_index, const char *name, const char *host_api_name, const uint32_t sample_rate)
{
    if (handle == NULL)
    {
        return failure(BAD_ARCTRACKER_HANDLE);
    }
    portaudio_config_t config = (portaudio_config_t) {
        .device_index = device_index,
        .sample_rate = (double) sample_rate,
    };
    snprintf(config.host_api_name, sizeof(config.host_api_name), "%s", host_api_name);
    snprintf(config.name, sizeof(config.name), "%s", name);
    handle->audio_config = config;
    if (handle->playback.stream_started)
    {
        close_portaudio_stream(handle->playback.pa_stream);
        printf("PortAudio stream closed\n");
        handle->playback.stream_started = false;
    }
    if (handle->playback.player == NULL)
    {
        handle->playback.player = player_create();
    }
    if (handle->playback.player == NULL)
    {
        return failure(PLAYER_INIT_FAILED);
    }
    const open_stream_result_t result = open_portaudio_stream(&handle->audio_config, &handle->playback.pa_stream, portaudio_callback, handle->playback.player);
    if (result.success)
    {
        handle->playback.sample_rate = result.sample_rate;
        handle->playback.reported_latency = result.reported_latency;
    }
    else
    {
        handle->playback.sample_rate = 0;
        handle->playback.reported_latency = 0;
        return failure(FAILED_TO_OPEN_STREAM);
    }
    if (handle->playback.player->initialised)
    {
        player_set_sample_rate(handle->playback.player, result.sample_rate);
    }
    else if (!player_init(handle->playback.player, handle->module, handle->playback.event_queue, handle->midi_queue, result.sample_rate))
    {
        player_destroy(handle->playback.player);
        handle->playback.player = NULL;
        close_portaudio_stream(handle->playback.pa_stream);
        return failure(PLAYER_INIT_FAILED);
    }
    if (!start_portaudio_stream(handle->playback.pa_stream))
    {
        close_portaudio_stream(handle->playback.pa_stream);
        return failure(FAILED_TO_START_STREAM);
    }
    handle->playback.stream_started = true;
    return SUCCESS;
}

api_result_t arctracker_use_default_output(arctracker_t *handle, const uint32_t sample_rate)
{
    const char *device_name = "";
    const char *host_api_name = "";
    return arctracker_use_output(handle, DEFAULT_PORTAUDIO_DEVICE_INDEX, device_name, host_api_name, sample_rate);
}

api_result_t arctracker_get_available_midi_count(midi_subsystem_t *handle, int *available_midi_count)
{
    *available_midi_count = 0;
    if (handle == NULL)
        return failure(BAD_MIDI_HANDLE);
    unsigned int count = 0;
    midi_get_device_count(handle, &count);
    *available_midi_count = (int) count;
    return SUCCESS;
}

api_result_t arctracker_get_available_midi_devices(midi_subsystem_t *handle, ui_midi_device_info_t *devices_out, const int requested_count)
{
    if (handle == NULL)
        return failure(BAD_ARCTRACKER_HANDLE);
    midi_device_info_t *devices = allocate_array(MAIN, sizeof(midi_device_info_t), requested_count);
    if (devices == NULL)
        return failure(MEMORY_ALLOCATION_FAILED);
    api_result_t result;
    if (!midi_get_devices(handle, devices, requested_count))
        result = failure(FAILED_TO_GET_AVAILABLE_MIDI_DEVICES);
    else
    {
        for (int i = 0; i < requested_count; i++)
            snprintf(devices_out[i].name, sizeof(devices_out[i].name), "%s", devices[i].name);
        result = SUCCESS;
    }
    deallocate(MAIN, devices);
    return result;
}

api_result_t arctracker_use_midi_device(midi_subsystem_t *handle, const char *name)
{
    if (handle == NULL)
        return failure(BAD_ARCTRACKER_HANDLE);
    if (!midi_use_device(handle, name))
        return failure(FAILED_TO_USE_MIDI_DEVICE);
    return SUCCESS;
}

api_result_t arctracker_midi_set_playback_channel(midi_subsystem_t *handle, const int channel)
{
    if (handle == NULL)
        return failure(BAD_MIDI_HANDLE);
    midi_set_playback_channel(handle, channel);
    return SUCCESS;
}

api_result_t arctracker_midi_set_playback_instrument(midi_subsystem_t *handle, const uint8_t instrument)
{
    if (handle == NULL)
        return failure(BAD_MIDI_HANDLE);
    midi_set_playback_instrument(handle, instrument);
    return SUCCESS;
}

api_result_t arctracker_midi_keyboard_note_on(const midi_subsystem_t *handle, const int note)
{
    if (handle == NULL)
        return failure(BAD_MIDI_HANDLE);
    keyboard_note_on(handle, note);
    return SUCCESS;
}

api_result_t arctracker_get_current_module(arctracker_t *handle, ui_module_info_t *module_info)
{
    if (handle == NULL)
        return failure(BAD_ARCTRACKER_HANDLE);
    memset(module_info, 0, sizeof(ui_module_info_t));
    if (handle->module != NULL)
        module_get_info(handle->module, module_info);
    return SUCCESS;
}

api_result_t arctracker_module_load(arctracker_t *handle, const char *mod_filename, ui_module_info_t *module_info)
{
    if (handle == NULL)
        return failure(BAD_ARCTRACKER_HANDLE);
    const load_module_result_t load_result = load_module(mod_filename);
    if (!load_result.file_read)
        return failure(FILE_OPEN_FAILED);
    if (!load_result.recognised_format)
        return failure(MODULE_TYPE_UNRECOGNISED);
    if (!load_result.module_loaded)
        return failure(MODULE_LOAD_FAILED);
    arctracker_player_shutdown(handle);
    if (handle->module != NULL)
        remove_module(handle);
    handle->module = load_result.module;
    module_get_info(handle->module, module_info);
    return SUCCESS;
}

api_result_t arctracker_module_save(const arctracker_t *handle, const char *mod_filename, const module_format_t format_type)
{
    if (handle == NULL)
        return failure(BAD_ARCTRACKER_HANDLE);
    if (handle->module == NULL)
        return failure(NO_MODULE_LOADED);
    if (mod_filename == NULL || strlen(mod_filename) == 0)
        return failure(BAD_FILENAME);
    format_t format;
    if (format_type == MODULE_FORMAT_ARCTM)
        format = format_arctm();
    else if (format_type == MODULE_FORMAT_MUSX)
        format = format_musx();
    else if (format_type == MODULE_FORMAT_DSKT)
        format = format_dskt();
    else if (format_type == MODULE_FORMAT_MOD)
        format = format_mod();
    else
    {
        // This would imply a bug in Arctracker rather than an error on the part of the API client.
        return failure(BAD_FORMAT);
    }
    if (!save_module(handle->module, mod_filename, format))
        return failure(MODULE_SAVE_FAILED);
    return SUCCESS;
}

api_result_t arctracker_get_instrument_info(arctracker_t *handle, const uint8_t slot, ui_instrument_info_t *instrument_info)
{
    if (handle == NULL)
        return failure(BAD_ARCTRACKER_HANDLE);
    if (handle->module == NULL)
        return failure(NO_MODULE_LOADED);
    if (instrument_info == NULL)
        return failure(BAD_BUFFER);
    module_get_instrument_info(handle->module, slot, instrument_info);
    return SUCCESS;
}

api_result_t arctracker_module_create(arctracker_t *handle, const new_module_params_t params, ui_module_info_t *module_info)
{
    if (handle == NULL)
        return failure(BAD_ARCTRACKER_HANDLE);
    module_t *module = module_create(params.num_tracks, 1, 1, 0);
    if (module == NULL || !module_init(module, params.default_pattern_length, params.lines_per_beat, params.beats_per_minute))
        return failure(MODULE_CREATE_FAILED);
    snprintf(module->name, sizeof(module->name), "%s", NEW_MODULE_TITLE);
    snprintf(module->author, sizeof(module->author), "%s", params.author);
    arctracker_player_shutdown(handle);
    if (handle->module != NULL)
        remove_module(handle);
    handle->module = module;
    module_get_info(handle->module, module_info);
    return SUCCESS;
}

api_result_t arctracker_get_pattern_lengths(arctracker_t *handle, int *pattern_lengths, const int num_patterns)
{
    if (handle == NULL)
        return failure(BAD_ARCTRACKER_HANDLE);
    if (handle->module == NULL)
        return failure(NO_MODULE_LOADED);
    if (pattern_lengths == NULL)
        return failure(BAD_PATTERN_LENGTH_BUFFER);
    const module_t *module = handle->module;
    if (num_patterns != module->num_patterns)
        return failure(INVALID_PATTERN_COUNT);
    for (int pattern = 0; pattern < num_patterns; pattern++)
        pattern_lengths[pattern] = module->patterns[pattern].num_lines;
    return SUCCESS;
}

api_result_t arctracker_player_start(arctracker_t *handle)
{
    if (handle == NULL)
        return failure(BAD_ARCTRACKER_HANDLE);
    if (handle->module == NULL)
        return failure(NO_MODULE_LOADED);
    if (!handle->portaudio_initialised)
        return failure(AUDIO_SYSTEM_NOT_INITIALISED);
    if (handle->playback.stream_started)
        return failure(PLAYER_ALREADY_RUNNING);
    if (has_error())
    {
        return failure(AUDIO_INIT_FAILED);
    }
    handle->playback.player = player_create();
    if (handle->playback.player == NULL)
    {
        return failure(PLAYER_INIT_FAILED);
    }
    const open_stream_result_t result = open_portaudio_stream(&handle->audio_config, &handle->playback.pa_stream, portaudio_callback, handle->playback.player);
    if (result.success)
    {
        handle->playback.sample_rate = result.sample_rate;
        handle->playback.reported_latency = result.reported_latency;
    }
    else
    {
        handle->playback.sample_rate = 0;
        handle->playback.reported_latency = 0;
        return failure(FAILED_TO_OPEN_STREAM);
    }
    if (!player_init(handle->playback.player, handle->module, handle->playback.event_queue, handle->midi_queue, result.sample_rate))
    {
        player_destroy(handle->playback.player);
        close_portaudio_stream(handle->playback.pa_stream);
        handle->playback.player = NULL;
        return failure(PLAYER_INIT_FAILED);
    }
    if (!start_portaudio_stream(handle->playback.pa_stream))
    {
        close_portaudio_stream(handle->playback.pa_stream);
        return failure(FAILED_TO_START_STREAM);
    }
    handle->playback.stream_started = true;
    return SUCCESS;
}

static int portaudio_callback(
    const void *input,
    void *output,
    const unsigned long frames_requested,
    const PaStreamCallbackTimeInfo *time_info,
    const PaStreamCallbackFlags status_flags,
    void *player)
{
    (void) input;
    (void) time_info;
    (void) status_flags;
    player_render_audio(player, output, frames_requested, false);
    return paContinue;
}

api_result_t arctracker_get_playback_state(arctracker_t *handle, ui_playback_state_t *playback_state)
{
    if (handle == NULL)
        return failure(BAD_ARCTRACKER_HANDLE);
    if (!handle->portaudio_initialised)
        return failure(AUDIO_SYSTEM_NOT_INITIALISED);
    playback_state->running = handle->playback.stream_started;
    playback_state->sample_rate = handle->playback.sample_rate;
    playback_state->reported_latency = handle->playback.reported_latency;
    return SUCCESS;
}

api_result_t arctracker_player_cmd(arctracker_t *handle, const player_command_t *command)
{
    if (handle == NULL)
        return failure(BAD_ARCTRACKER_HANDLE);
    if (handle->playback.player == NULL)
        return failure(PLAYER_NOT_INITIALISED);
    if (!player_queue_command(handle->playback.player, *command))
        return failure(QUEUE_FULL);
    return SUCCESS;
}

api_result_t arctracker_poll_playback_event(arctracker_t *handle, bool *event_found, player_event_t *event)
{
    if (handle == NULL)
        return failure(BAD_ARCTRACKER_HANDLE);
    *event_found = event_queue_read(handle->playback.event_queue, event);
    return SUCCESS;
}

api_result_t arctracker_poll_export_event(arctracker_t *handle, bool *event_found, player_event_t *event)
{
    if (handle == NULL)
        return failure(BAD_ARCTRACKER_HANDLE);
    *event_found = event_queue_read(handle->export.event_queue, event);
    return SUCCESS;
}

api_result_t arctracker_get_transport_state(arctracker_t *handle, ui_transport_state_t *transport_state)
{
    if (handle == NULL)
        return failure(BAD_ARCTRACKER_HANDLE);
    if (handle->playback.player)
    {
        get_player_transport_state(&handle->playback, handle->module, transport_state);
        return SUCCESS;
    }
    const int pattern_no = handle->module->sequence[0];
    transport_state->playing = false;
    transport_state->playback_available = false;
    transport_state->looping = false;
    transport_state->sequence_pos = 0;
    transport_state->pattern_index = 0;
    transport_state->pattern_no = pattern_no;
    transport_state->pattern_length = handle->module->patterns[pattern_no].num_lines;
    transport_state->current_bpm = 0;
    return SUCCESS;
}

api_result_t arctracker_get_track_state(arctracker_t *handle, const int track, ui_track_state_t *track_state)
{
    if (handle == NULL)
        return failure(BAD_ARCTRACKER_HANDLE);
    if (handle->module == NULL)
        return failure(NO_MODULE_LOADED);
    if (track < 0 || track >= handle->module->num_tracks)
        return failure(INVALID_TRACK_NUMBER);
    track_state->effects_displayed = handle->module->tracks[track].effects_displayed;
    track_state->muted = handle->module->tracks[track].muted;
    if (handle->playback.player)
        track_state->panning = audio_channel_get_stereo(handle->playback.player->tracks[track].audio_channel);
    else
        track_state->panning = handle->module->tracks[track].panning;
    return SUCCESS;
}

api_result_t arctracker_toggle_mute_state(arctracker_t *handle, const int track)
{
    if (handle == NULL)
        return failure(BAD_ARCTRACKER_HANDLE);
    if (handle->module == NULL)
        return failure(NO_MODULE_LOADED);
    if (track < 0 || track >= handle->module->num_tracks)
        return failure(INVALID_TRACK_NUMBER);
    module_toggle_mute_state(handle->module, track);
    return SUCCESS;
}

api_result_t arctracker_set_effects_displayed(arctracker_t *handle, const int track, const int effects_displayed)
{
    if (handle == NULL)
        return failure(BAD_ARCTRACKER_HANDLE);
    if (handle->module == NULL)
        return failure(NO_MODULE_LOADED);
    if (track < 0 || track >= handle->module->num_tracks)
        return failure(INVALID_TRACK_NUMBER);
    if (effects_displayed < 0 || effects_displayed > 4)
        return failure(INVALID_EFFECTS_DISPLAYED);
    module_set_effects_displayed(handle->module, track, effects_displayed);
    return SUCCESS;
}

api_result_t arctracker_get_and_reset_peak_levels(arctracker_t *handle, ui_peak_level_t *peak_levels)
{
    if (handle == NULL)
        return failure(BAD_ARCTRACKER_HANDLE);
    if (!handle->playback.stream_started)
    {
        peak_levels->left = 0.0f;
        peak_levels->right = 0.0f;
        return SUCCESS;
    }
    player_get_and_reset_peaks(handle->playback.player, &peak_levels->left, &peak_levels->right);
    return SUCCESS;
}

api_result_t arctracker_get_export_state(arctracker_t *handle, ui_export_state_t *export_state)
{
    export_state->running = false;
    export_state->failed = false;
    export_state->percent_complete = 0;
    export_state->error_message[0] = '\0';
    if (handle == NULL)
    {
        return failure(BAD_ARCTRACKER_HANDLE);
    }
    switch (handle->export_state)
    {
        case RENDERING:
            export_state->running = true;
            export_state->failed = false;
            export_state->percent_complete = handle->export.player->sequence.sequence_index * 100 / handle->module->sequence_length;
            export_state->error_message[0] = '\0';
            break;
        case WRITING:
            export_state->running = true;
            export_state->failed = false;
            export_state->percent_complete = 100;
            export_state->error_message[0] = '\0';
            break;
        case COMPLETE:
            export_state->running = false;
            export_state->failed = false;
            export_state->percent_complete = 100;
            export_state->error_message[0] = '\0';
            break;
        case FAILED:
            export_state->running = false;
            export_state->failed = true;
            export_state->percent_complete = 0;
            snprintf(export_state->error_message, sizeof(export_state->error_message), "%s", get_error_message());
            break;
        default:
            export_state->running = false;
            export_state->failed = false;
            export_state->percent_complete = 0;
            export_state->error_message[0] = '\0';
            break;
    }
    return SUCCESS;
}

static void get_player_transport_state(const playback_audio_subsystem_t *playback, module_t *module, ui_transport_state_t *transport_state)
{
    const player_t *player = playback->player;
    const sequence_t sequence = player->sequence;
    const int pattern_no = module->sequence[sequence.sequence_index];
    transport_state->playing = player->playing;
    transport_state->playback_available = playback->stream_started;
    transport_state->current_bpm = player->current_bpm;
    transport_state->looping = player->sequence.looping_state.looping;
    transport_state->sequence_pos = sequence.sequence_index;
    transport_state->pattern_index = sequence.pattern_index;
    transport_state->pattern_no = pattern_no;
    transport_state->pattern_length = module->patterns[pattern_no].num_lines;
}

api_result_t arctracker_get_pattern(arctracker_t *handle, const int pattern_no, ui_pattern_event_t *pattern_buffer, const int requested_lines, const int requested_tracks)
{
    if (handle == NULL)
        return failure(BAD_ARCTRACKER_HANDLE);
    if (handle->module == NULL)
        return failure(NO_MODULE_LOADED);
    const module_t *module = handle->module;
    if (pattern_buffer == NULL)
        return failure(BAD_BUFFER);
    if (pattern_no < 0 || pattern_no >= module->num_patterns)
        return failure(INVALID_PATTERN_NUMBER);
    const pattern_t pattern = module->patterns[pattern_no];
    if (requested_tracks <= 0 || requested_tracks > module->num_tracks)
        return failure(INVALID_TRACK_COUNT);
    if (requested_lines <= 0 || requested_lines > pattern.num_lines)
        return failure(INVALID_LINE_COUNT);
    if (pattern.events == NULL)
    {
        // This one implies a bug in Arctracker rather than an error on the part of the API client.
        return failure(INVALID_PATTERN_DATA);
    }
    const size_t requested_events = (size_t) requested_lines * (size_t) requested_tracks;
    memset(pattern_buffer, 0, sizeof(ui_pattern_event_t) * requested_events);
    event_t *events = pattern.events;
    ui_pattern_event_t *line_buffer = pattern_buffer;
    for (int line = 0; line < requested_lines; line++)
    {
        if (line < pattern.num_lines)
            copy_pattern_line(line_buffer, events, requested_tracks, module->num_tracks);
        line_buffer += requested_tracks;
        events += module->track_capacity;
    }
    return SUCCESS;
}

static void copy_pattern_line(ui_pattern_event_t *line_buffer, event_t *events, const int requested_tracks, const int module_tracks)
{
    ui_pattern_event_t *event_buffer = line_buffer;
    event_t *event = events;
    for (int track = 0; track < requested_tracks; track++)
    {
        if (track < module_tracks)
            to_ui_event(event_buffer, event);
        event_buffer++;
        event++;
    }
}

static void to_ui_event(ui_pattern_event_t *event_buffer, event_t *event)
{
    event_buffer->note = event->note;
    event_buffer->sample_no = event->instrument_no;
    for (int effect_no = 0; effect_no < 4; effect_no++)
    {
        const effect_t effect = event->effects[effect_no];
        event_buffer->effects[effect_no].effect_code[0] = (int) high_nybble(effect.command);
        event_buffer->effects[effect_no].effect_code[1] = (int) low_nybble(effect.command);
        event_buffer->effects[effect_no].effect_data[0] = (int) high_nybble(effect.data);
        event_buffer->effects[effect_no].effect_data[1] = (int) low_nybble(effect.data);
    }
}

static void to_internal_event(event_t *event_buffer, const ui_pattern_event_t *event)
{
    memset(event_buffer, 0, sizeof(event_t));
    event_buffer->note = event->note;
    event_buffer->instrument_no = event->sample_no;
    for (int effect_no = 0; effect_no < 4; effect_no++)
    {
        const ui_effect_t effect = event->effects[effect_no];
        // Reading left to right gives us most significant nybble first.
        event_buffer->effects[effect_no].command =
                ((effect.effect_code[0] & 0xf) << 4)
                + (effect.effect_code[1] & 0xf);
        event_buffer->effects[effect_no].data =
                ((effect.effect_data[0] & 0xf) << 4)
                + (effect.effect_data[1] & 0xf);
    }
}

api_result_t arctracker_export_audio(arctracker_t *handle, const char *output_filename, const int sample_rate)
{
    if (handle == NULL)
        return failure(BAD_ARCTRACKER_HANDLE);
    if (handle->module == NULL)
        return failure(NO_MODULE_LOADED);
    if (handle->export.thread_active)
        return failure(PLAYER_ALREADY_RUNNING);
    if (!export_init(output_filename, sample_rate, &handle->export.wav_export))
        return failure(EXPORT_INIT_FAILED);
    handle->export.player = player_create();
    if (handle->export.player == NULL)
        return failure(EXPORT_INIT_FAILED);
    if (!player_init(handle->export.player, handle->module, handle->export.event_queue, handle->midi_queue, sample_rate))
    {
        player_destroy(handle->export.player);
        handle->export.player = NULL;
        return failure(EXPORT_INIT_FAILED);
    }
    arc_thread_t export_thread;
    if (!arc_thread_create(&export_thread, run_export, handle))
    {
        player_destroy(handle->export.player);
        handle->export.player = NULL;
        return failure(EXPORT_THREAD_CREATE_FAILED);
    }
    handle->export.thread_active = true;
    handle->export.audio_thread = export_thread;
    handle->export_state = RENDERING;
    return SUCCESS;
}

static void run_export(void *arg)
{
    arctracker_t *arctracker = arg;
    const export_audio_subsystem_t export_subsystem = arctracker->export;
    wav_export_t wav_export = export_subsystem.wav_export;
    player_queue_command(arctracker->export.player, (player_command_t) {
        .cmd_type = TOGGLE_PLAY,
    });
    while (arctracker->export_state == RENDERING)
    {
        const player_render_audio_result_t result = player_render_audio(export_subsystem.player, wav_export.audio_buffer, wav_export.audio_buffer_size, true);
        const unsigned long frames_filled = wav_export.audio_buffer_size - (unsigned long) result.frames_unfilled;
        if (frames_filled > 0)
        {
            if (!export_collect_audio(&wav_export, frames_filled))
            {
                arctracker->export_state = FAILED;
                return;
            }
        }
        if (result.song_ended)
        {
            arctracker->export_state = WRITING;
        }
    }
    arctracker->export_state = export_finish(&wav_export) ? COMPLETE : FAILED;
}

api_result_t arctracker_export_sample(arctracker_t *handle, const int instrument_no, const char *output_filename)
{
    if (handle == NULL)
        return failure(BAD_ARCTRACKER_HANDLE);
    if (handle->module == NULL)
        return failure(NO_MODULE_LOADED);
    if (instrument_no < 0 || instrument_no >= NUM_INSTRUMENT_SLOTS)
        return failure(INVALID_INSTRUMENT_INDEX);
    const instrument_t instrument = handle->module->instruments[instrument_no];
    if (!instrument.assigned)
        return failure(BAD_INSTRUMENT_INDEX);
    if (!export_sample(handle->module, instrument_no, output_filename))
        return failure(EXPORT_SAMPLE_FAILED);
    return SUCCESS;
}

api_result_t arctracker_player_shutdown(arctracker_t *handle)
{
    if (handle == NULL)
    {
        return failure(BAD_ARCTRACKER_HANDLE);
    }
    if (handle->playback.stream_started)
    {
        close_portaudio_stream(handle->playback.pa_stream);
        printf("PortAudio stream closed\n");
        handle->playback.stream_started = false;
    }
    if (handle->playback.player)
    {
        printf("Destroying player\n");
        player_destroy(handle->playback.player);
        handle->playback.player = NULL;
        printf("Player destroyed\n");
    }
    return SUCCESS;
}

api_result_t arctracker_export_cleanup(arctracker_t *handle)
{
    if (handle == NULL)
        return failure(BAD_ARCTRACKER_HANDLE);
    if (!handle->export.thread_active)
        return failure(EXPORT_NOT_STARTED);
    arc_thread_join(&handle->export.audio_thread);
    handle->export.thread_active = false;
    player_destroy(handle->export.player);
    handle->export.player = NULL;
    handle->export_state = IDLE;
    return SUCCESS;
}

api_result_t arctracker_edit_get_event(arctracker_t *handle, const int pattern_no, const int pattern_index, const int track, ui_pattern_event_t *event_buffer)
{
    if (handle == NULL)
        return failure(BAD_ARCTRACKER_HANDLE);
    if (handle->module == NULL)
        return failure(NO_MODULE_LOADED);
    if (event_buffer == NULL)
        return failure(BAD_EVENT_BUFFER);
    event_t event = {0};
    const edit_result_t result = editor_get_event(handle->module, pattern_no, pattern_index, track, &event);
    if (!result.success)
        return failure(result.error_message);
    to_ui_event(event_buffer, &event);
    return SUCCESS;
}

api_result_t arctracker_edit_set_event(arctracker_t *handle, const int pattern_no, const int pattern_index, const int track, const ui_pattern_event_t *event)
{
    if (handle == NULL)
        return failure(BAD_ARCTRACKER_HANDLE);
    if (handle->module == NULL)
        return failure(NO_MODULE_LOADED);
    if (event == NULL)
        return failure(BAD_EVENT_BUFFER);
    if (handle->playback.player->playing)
        return failure(PLAYER_PLAYING);
    event_t internal_event;
    to_internal_event(&internal_event, event);
    const edit_result_t result = editor_set_event(handle->module, pattern_no, pattern_index, track, &internal_event);
    if (!result.success)
        return failure(result.error_message);
    return SUCCESS;
}

api_result_t arctracker_edit_get_sequence(arctracker_t *handle, int *sequence, const int expected_sequence_len)
{
    if (handle == NULL)
        return failure(BAD_ARCTRACKER_HANDLE);
    if (handle->module == NULL)
        return failure(NO_MODULE_LOADED);
    if (sequence == NULL)
        return failure(BAD_SEQUENCE_BUFFER);
    const module_t *module = handle->module;
    if (expected_sequence_len != module->sequence_length)
        return failure(INVALID_SEQUENCE_LENGTH);
    memcpy(sequence, module->sequence, module->sequence_length * sizeof(int));
    return SUCCESS;
}

api_result_t arctracker_edit_set_sequence(arctracker_t *handle, const int *new_sequence, const int new_sequence_len)
{
    if (handle == NULL)
        return failure(BAD_ARCTRACKER_HANDLE);
    if (handle->module == NULL)
        return failure(NO_MODULE_LOADED);
    if (new_sequence == NULL)
        return failure(BAD_SEQUENCE_BUFFER);
    if (new_sequence_len <= 0)
        return failure(INVALID_SEQUENCE_LENGTH);
    if (handle->playback.player->playing)
        return failure(PLAYER_PLAYING);
    const edit_result_t result = editor_set_sequence(handle->module, new_sequence, new_sequence_len);
    if (!result.success)
        return failure(result.error_message);
    player_sequence_changed(handle->playback.player, handle->module);
    return SUCCESS;
}

api_result_t arctracker_edit_create_pattern(arctracker_t *handle, const int pattern_length, int *new_pattern_no)
{
    if (handle == NULL)
        return failure(BAD_ARCTRACKER_HANDLE);
    if (handle->module == NULL)
        return failure(NO_MODULE_LOADED);
    if (pattern_length < 1 || pattern_length > MAX_PATTERN_LENGTH)
        return failure(INVALID_PATTERN_LENGTH);
    if (new_pattern_no == NULL)
        return failure(BAD_BUFFER);
    if (handle->playback.player->playing)
        return failure(PLAYER_PLAYING);
    const edit_result_t result = editor_create_pattern(handle->module, pattern_length, new_pattern_no);
    if (!result.success)
        return failure(result.error_message);
    return SUCCESS;
}

api_result_t arctracker_edit_delete_pattern(arctracker_t *handle, const int pattern_no)
{
    if (handle == NULL)
        return failure(BAD_ARCTRACKER_HANDLE);
    if (handle->module == NULL)
        return failure(NO_MODULE_LOADED);
    if (pattern_no != handle->module->num_patterns - 1)
        return failure(INVALID_PATTERN_NUMBER);
    if (handle->playback.player->playing)
        return failure(PLAYER_PLAYING);
    const edit_result_t result = editor_delete_pattern(handle->module, pattern_no);
    if (!result.success)
        return failure(result.error_message);
    return SUCCESS;
}

api_result_t arctracker_edit_set_pattern_length(arctracker_t *handle, const int pattern_no, const int new_length)
{
    if (handle == NULL)
        return failure(BAD_ARCTRACKER_HANDLE);
    if (handle->module == NULL)
        return failure(NO_MODULE_LOADED);
    if (pattern_no < 0 || pattern_no >= handle->module->num_patterns)
        return failure(INVALID_PATTERN_NUMBER);
    if (new_length < 1 || new_length > MAX_PATTERN_LENGTH)
        return failure(INVALID_PATTERN_LENGTH);
    if (handle->playback.player->playing)
        return failure(PLAYER_PLAYING);
    const edit_result_t result = editor_set_pattern_length(handle->module, pattern_no, new_length);
    if (!result.success)
        return failure(result.error_message);
    const player_command_t command = {
        .cmd_type = PATTERN_LENGTH_CHANGED,
        .data = (player_command_data_t) {
            .pattern_length_changed = (pattern_length_changed_command_t) {
                .pattern_no = pattern_no,
            },
        },
    };
    arctracker_player_cmd(handle, &command);
    return SUCCESS;
}

api_result_t arctracker_edit_set_instrument(arctracker_t *handle, const uint8_t slot, const ui_instrument_update_t instrument_update)
{
    if (handle == NULL)
        return failure(BAD_ARCTRACKER_HANDLE);
    if (handle->module == NULL)
        return failure(NO_MODULE_LOADED);
    sample_t sample = {0};
    if (instrument_update.assigned)
    {
        if (instrument_update.sample_index >= handle->module->sample_slots)
            return failure(INVALID_SAMPLE_INDEX);
        sample = handle->module->samples[instrument_update.sample_index];
        if (sample.sample_length == 0)
            return failure(INVALID_SAMPLE_INDEX);
    }
    int repeat_length = 0;
    if (instrument_update.assigned && instrument_update.repeats)
    {
        if (instrument_update.repeat_start < 0 || instrument_update.repeat_start >= sample.sample_length - 1)
            return failure(INVALID_REPEAT_START);
        if (instrument_update.repeat_end <= instrument_update.repeat_start || instrument_update.repeat_end >= sample.sample_length)
            return failure(INVALID_REPEAT_END);
        // Plus one because the sample at repeat_end is included in the loop:
        repeat_length = 1 + instrument_update.repeat_end - instrument_update.repeat_start;
    }
    if (instrument_update.base_note < LOWEST_NOTE || instrument_update.base_note > HIGHEST_NOTE)
        return failure(INVALID_BASE_NOTE);
    if (instrument_update.fine_tuning < -128 || instrument_update.fine_tuning > 127)
        return failure(INVALID_FINE_TUNING);
    const edit_result_t result = editor_update_instrument(
        handle->module,
        slot,
        instrument_update.assigned,
        instrument_update.name,
        (uint8_t) instrument_update.default_volume,
        instrument_update.transpose,
        instrument_update.repeats,
        instrument_update.repeat_start,
        repeat_length,
        instrument_update.sample_index);
    if (!result.success)
        return failure(result.error_message);
    editor_update_sample(handle->module, instrument_update.sample_index, instrument_update.base_note, instrument_update.fine_tuning);
    player_instrument_changed(handle->playback.player, slot);
    return SUCCESS;
}

api_result_t arctracker_edit_load_sample(arctracker_t *handle, const char *filename, ui_sample_info_t *sample_info)
{
    if (handle == NULL)
        return failure(BAD_ARCTRACKER_HANDLE);
    if (handle->module == NULL)
        return failure(NO_MODULE_LOADED);
    if (sample_info == NULL)
        return failure(BAD_BUFFER);
    int sample_index;
    sample_t linked_sample;
    const edit_result_t result = editor_load_sample(handle->module, filename, &sample_index, &linked_sample);
    if (!result.success)
        return failure(result.error_message);
    sample_info->sample_index = sample_index;
    sample_info->sample_length = linked_sample.sample_length;
    sample_info->sample_rate = linked_sample.sample_rate;
    sample_info->base_note = linked_sample.base_note;
    sample_info->fine_tuning = (int) linked_sample.finetune;
    return SUCCESS;
}

api_result_t arctracker_edit_set_module_meta_data(
    arctracker_t *handle,
    const char *name,
    const char *author,
    const int default_pattern_length,
    const ui_interpolation_type_t interpolation_type,
    const ui_volume_mapping_type_t volume_mapping_type,
    const bool relative_pitch_bend)
{
    if (handle == NULL)
        return failure(BAD_ARCTRACKER_HANDLE);
    if (handle->module == NULL)
        return failure(NO_MODULE_LOADED);
    if (name == NULL)
        return failure(MODULE_NAME_MISSING);
    if (strlen(name) > MAX_LEN_TUNE_NAME)
        return failure(MODULE_NAME_TOO_LONG);
    if (author == NULL)
        return failure(AUTHOR_MISSING);
    if (strlen(author) > MAX_LEN_AUTHOR)
        return failure(AUTHOR_TOO_LONG);
    if (default_pattern_length < 1 || default_pattern_length > MAX_PATTERN_LENGTH)
        return failure(INVALID_PATTERN_LENGTH);
    const edit_result_t result = editor_set_module_title(handle->module, name, author, (uint16_t) default_pattern_length);
    if (!result.success)
        return failure(result.error_message);
    bool playback_policy_changed = false;
    if (interpolation_type == ARCTRACKER && handle->module->interpolation_type == INTERPOLATE_NONE)
    {
        handle->module->interpolation_type = INTERPOLATE_LINEAR;
        playback_policy_changed = true;
    }
    else if (interpolation_type == ARCHIMEDES && handle->module->interpolation_type == INTERPOLATE_LINEAR)
    {
        handle->module->interpolation_type = INTERPOLATE_NONE;
        playback_policy_changed = true;
    }
    if (volume_mapping_type == UI_VOLUME_ARCHIMEDES && handle->module->volume_mapping_type == VOLUME_AMIGA)
    {
        handle->module->volume_mapping_type = VOLUME_ARCHIMEDES;
        playback_policy_changed = true;
    }
    else if (volume_mapping_type == UI_VOLUME_AMIGA && handle->module->volume_mapping_type == VOLUME_ARCHIMEDES)
    {
        handle->module->volume_mapping_type = VOLUME_AMIGA;
        playback_policy_changed = true;
    }
    if (relative_pitch_bend != handle->module->relative_pitch_bend)
    {
        handle->module->relative_pitch_bend = relative_pitch_bend;
        playback_policy_changed = true;
    }
    if (playback_policy_changed)
    {
        player_playback_policy_changed(handle->playback.player);
    }
    return SUCCESS;
}

api_result_t arctracker_edit_set_num_tracks(arctracker_t *handle, const int num_tracks, const bool init_new_tracks)
{
    if (handle == NULL)
        return failure(BAD_ARCTRACKER_HANDLE);
    if (handle->module == NULL)
        return failure(NO_MODULE_LOADED);
    if (handle->playback.player->playing)
        return failure(PLAYER_PLAYING);
    if (num_tracks < 1 || num_tracks > MAX_TRACKS)
        return failure(INVALID_TRACK_COUNT);
    const player_restore_state_t player_state = player_get_restore_state(handle->playback.player);
    arctracker_player_shutdown(handle);
    const edit_result_t edit_result = editor_set_num_tracks(handle->module, num_tracks, init_new_tracks);
    if (!edit_result.success)
        return failure(edit_result.error_message);
    api_result_t restart_result = arctracker_player_start(handle);
    player_restore_state(handle->playback.player, player_state);
    if (!restart_result.success)
        return failure(restart_result.error_message);
    return SUCCESS;
}

api_result_t arctracker_edit_set_tempo(arctracker_t *handle, const uint8_t lines_per_beat, const uint8_t beats_per_minute)
{
    if (handle == NULL)
        return failure(BAD_ARCTRACKER_HANDLE);
    if (handle->module == NULL)
        return failure(NO_MODULE_LOADED);
    if (beats_per_minute > 0 && lines_per_beat == 0)
        return failure(TEMPO_UNDEFINED);
    module_set_lines_per_beat(handle->module, lines_per_beat);
    module_set_initial_bpm(handle->module, beats_per_minute);
    player_initial_bpm_changed(handle->playback.player);
    return SUCCESS;
}

api_result_t arctracker_edit_set_panning(arctracker_t *handle, const uint8_t track, const uint8_t panning)
{
    if (handle == NULL)
        return failure(BAD_ARCTRACKER_HANDLE);
    if (handle->module == NULL)
        return failure(NO_MODULE_LOADED);
    if (track >= handle->module->num_tracks)
        return failure(INVALID_TRACK_NUMBER);
    module_set_initial_panning(handle->module, track, panning);
    player_initial_track_panning_changed(handle->playback.player, track);
    return SUCCESS;
}

api_result_t arctracker_destroy(arctracker_t *handle)
{
    if (handle == NULL)
    {
        return failure(BAD_ARCTRACKER_HANDLE);
    }
    api_result_t result = arctracker_player_shutdown(handle);
    if (!result.success)
    {
        fprintf(stderr, "%s\n", result.error_message);
    }
    if (handle->module != NULL)
    {
        remove_module(handle);
    }
    event_queue_destroy(handle->playback.event_queue);
    event_queue_destroy(handle->export.event_queue);
    midi_queue_destroy(handle->midi_queue);
    if (handle->portaudio_initialised && !stop_portaudio())
    {
        // PortAudio returned an error code when terminating, but the utility of that is only
        // that it might indicate a bug in Arctracker. It is not worth reporting to the user.
        fprintf(stderr, "%s\n", get_error_message());
    }
    deallocate(MAIN, handle);
    assert(resource_count_for(MAIN) == 0);
    assert(resource_count_for(MODULE) == 0);
    assert(resource_count_for(PLAYER) == 0);
    assert(resource_count_for(AUDIO) == 0);
    return SUCCESS;
}

api_result_t arctracker_midi_destroy(midi_subsystem_t *midi)
{
    if (midi == NULL)
        return failure(BAD_MIDI_HANDLE);
    midi_destroy(midi);
    return SUCCESS;
}

static void remove_module(arctracker_t *arctracker)
{
    module_destroy(arctracker->module);
    arctracker->module = NULL;
}

static api_result_t failure(char *error_message)
{
    api_result_t result = {
        .success = false,
        .error_message = {0},
    };
    if (has_error())
        snprintf(result.error_message, sizeof result.error_message, "%s: (%s)", error_message, get_error_message());
    else
        snprintf(result.error_message, sizeof result.error_message, "%s", error_message);
    clear_error_state();
    return result;
}
