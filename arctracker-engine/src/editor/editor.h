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

#ifndef ARCTRACKER_ENGINE_EDITOR_H
#define ARCTRACKER_ENGINE_EDITOR_H

#include "player/module.h"

typedef struct {
    bool success;
    char *error_message;
} edit_result_t;

static const edit_result_t EDIT_SUCCESS = {
    .success = true,
};

edit_result_t editor_get_event(const module_t *module, int pattern_no, int pattern_index, int track, event_t *event_buffer);

edit_result_t editor_set_event(const module_t *module, int pattern_no, int pattern_index, int track, const event_t *new_event);

edit_result_t editor_set_sequence(module_t *module, const int *new_sequence, int new_sequence_len);

edit_result_t editor_create_pattern(module_t *module, int pattern_length, int *new_pattern_no);

edit_result_t editor_delete_pattern(module_t *module, int pattern_no);

edit_result_t editor_set_pattern_length(const module_t *module, int pattern_no, int pattern_length);

edit_result_t editor_update_instrument(
    module_t *module,
    uint8_t instrument_index,
    bool assigned,
    const char *name,
    uint8_t default_volume,
    int transpose,
    bool repeats,
    int repeat_offset,
    int repeat_length,
    int sample_index
);

void editor_update_sample(const module_t *module, int sample_index, int base_note, int fine_tuning);

edit_result_t editor_load_sample(module_t *module, const char *filename, int *sample_index, sample_t *linked_sample);

edit_result_t editor_set_module_title(module_t *module, const char *name, const char *author, uint16_t default_pattern_length);

edit_result_t editor_set_num_tracks(module_t *module, uint32_t num_tracks, bool init_new_tracks);

#endif //ARCTRACKER_ENGINE_EDITOR_H
