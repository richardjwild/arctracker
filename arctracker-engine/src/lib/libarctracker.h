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

#ifndef ARCTRACKER_LIBARCTRACKER_H
#define ARCTRACKER_LIBARCTRACKER_H

#include <stdint.h>
#include "midi/midi.h"
#include "ui/ui.h"
#include "player/player_command.h"
#include "ui/player_event.h"

#define ERROR_MESSAGE_BUFFER_SIZE 256

typedef struct arctracker_handle arctracker_t;

typedef struct {
    bool success;
    char error_message[ERROR_MESSAGE_BUFFER_SIZE];
} api_result_t;

typedef struct {
    arctracker_t *arctracker_handle;
    midi_subsystem_t *midi_handle;
} arctracker_init_result_t;

typedef struct {
    int num_tracks;
    int default_pattern_length;
    int lines_per_beat;
    int beats_per_minute;
    const char *author;
} new_module_params_t;

typedef enum {
    MODULE_FORMAT_ARCTM = 0,
    MODULE_FORMAT_MUSX = 1,
    MODULE_FORMAT_DSKT = 2,
    MODULE_FORMAT_MOD = 3,
} module_format_t;

api_result_t arctracker_init(arctracker_init_result_t *handles);

api_result_t arctracker_get_available_output_count(arctracker_t *handle, int *available_output_count);

api_result_t arctracker_get_available_outputs(arctracker_t *handle, ui_audio_device_info_t *output_devices, int requested_outputs);

api_result_t arctracker_use_output(arctracker_t *handle, int device_index, const char *name, const char *host_api_name, uint32_t sample_rate);

api_result_t arctracker_use_default_output(arctracker_t *handle, uint32_t sample_rate);

api_result_t arctracker_get_available_midi_count(midi_subsystem_t *handle, int *available_midi_count);

api_result_t arctracker_get_available_midi_devices(midi_subsystem_t *handle, ui_midi_device_info_t *devices_out, int requested_count);

api_result_t arctracker_use_midi_device(midi_subsystem_t *handle, const char *name);

api_result_t arctracker_midi_set_playback_channel(midi_subsystem_t *handle, int channel);

api_result_t arctracker_midi_set_playback_instrument(midi_subsystem_t *handle, uint8_t instrument);

api_result_t arctracker_midi_keyboard_note_on(const midi_subsystem_t *handle, int note);

api_result_t arctracker_get_current_module(arctracker_t *handle, ui_module_info_t *module_info);

api_result_t arctracker_module_load(arctracker_t *handle, const char *mod_filename, ui_module_info_t *module_info);

api_result_t arctracker_module_save(const arctracker_t *handle, const char *mod_filename, module_format_t format_type);

api_result_t arctracker_get_instrument_info(arctracker_t *handle, uint8_t slot, ui_instrument_info_t *instrument_info);

api_result_t arctracker_get_pattern_lengths(arctracker_t *handle, int *pattern_lengths, int num_patterns);

api_result_t arctracker_module_create(arctracker_t *handle, new_module_params_t params, ui_module_info_t *module_info);

api_result_t arctracker_player_start(arctracker_t *handle);

api_result_t arctracker_get_playback_state(arctracker_t *handle, ui_playback_state_t *playback_state);

api_result_t arctracker_player_cmd(arctracker_t *handle, const player_command_t *command);

api_result_t arctracker_poll_playback_event(arctracker_t *handle, bool *event_found, player_event_t *event);

api_result_t arctracker_poll_export_event(arctracker_t *handle, bool *event_found, player_event_t *event);

api_result_t arctracker_get_transport_state(arctracker_t *handle, ui_transport_state_t *transport_state);

api_result_t arctracker_get_track_state(arctracker_t *handle, int track, ui_track_state_t *track_state);

api_result_t arctracker_toggle_mute_state(arctracker_t *handle, int track);

api_result_t arctracker_set_effects_displayed(arctracker_t *handle, int track, int effects_displayed);

api_result_t arctracker_get_and_reset_peak_levels(arctracker_t *handle, ui_peak_level_t *peak_levels);

api_result_t arctracker_get_export_state(arctracker_t *handle, ui_export_state_t *export_state);

api_result_t arctracker_get_pattern(arctracker_t *handle, int pattern_no, ui_pattern_event_t *pattern_buffer, int requested_lines, int requested_tracks);

api_result_t arctracker_export_audio(arctracker_t *handle, const char *output_filename, int sample_rate);

api_result_t arctracker_export_sample(arctracker_t *handle, int instrument_no, const char *output_filename);

api_result_t arctracker_player_shutdown(arctracker_t *handle);

api_result_t arctracker_export_cleanup(arctracker_t *handle);

api_result_t arctracker_edit_get_event(arctracker_t *handle, int pattern_no, int pattern_index, int track, ui_pattern_event_t *event_buffer);

api_result_t arctracker_edit_set_event(arctracker_t *handle, int pattern_no, int pattern_index, int track, const ui_pattern_event_t *event);

api_result_t arctracker_edit_get_sequence(arctracker_t *handle, int *sequence, int expected_sequence_len);

api_result_t arctracker_edit_set_sequence(arctracker_t *handle, const int *new_sequence, int new_sequence_len);

api_result_t arctracker_edit_create_pattern(arctracker_t *handle, int pattern_length, int *new_pattern_no);

api_result_t arctracker_edit_delete_pattern(arctracker_t *handle, int pattern_no);

api_result_t arctracker_edit_set_pattern_length(arctracker_t *handle, int pattern_no, int new_length);

api_result_t arctracker_edit_set_instrument(arctracker_t *handle, uint8_t slot, ui_instrument_update_t instrument_update);

api_result_t arctracker_edit_load_sample(arctracker_t *handle, const char *filename, ui_sample_info_t *sample_info);

api_result_t arctracker_edit_set_module_meta_data(
    arctracker_t *handle,
    const char *name,
    const char *author,
    int default_pattern_length,
    ui_interpolation_type_t interpolation_type,
    ui_volume_mapping_type_t volume_mapping_type,
    bool relative_pitch_bend);

api_result_t arctracker_edit_set_num_tracks(arctracker_t *handle, int num_tracks, bool init_new_tracks);

api_result_t arctracker_edit_set_tempo(arctracker_t *handle, uint8_t lines_per_beat, uint8_t beats_per_minute);

api_result_t arctracker_edit_set_panning(arctracker_t *handle, uint8_t track, uint8_t panning);

api_result_t arctracker_destroy(arctracker_t *handle);

api_result_t arctracker_midi_destroy(midi_subsystem_t *midi);

#endif //ARCTRACKER_LIBARCTRACKER_H
