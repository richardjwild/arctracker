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

#include "editor.h"
#include <stdio.h>
#include "messages.h"
#include "io/error.h"
#include "loader/loader.h"
#include "memory/bits.h"
#include "memory/heap.h"

static edit_result_t get_event(const module_t *, int, int, int, event_t **);
static edit_result_t failure(char *);

edit_result_t editor_get_event(const module_t *module, const int pattern_no, const int pattern_index, const int track, event_t *event_buffer)
{
    if (event_buffer == NULL)
        return failure(BAD_EVENT_BUFFER);
    event_t *event = NULL;
    const edit_result_t result = get_event(module, pattern_no, pattern_index, track, &event);
    if (!result.success)
        return result;
    *event_buffer = *event;
    return EDIT_SUCCESS;
}

edit_result_t editor_set_event(const module_t *module, const int pattern_no, const int pattern_index, const int track, const event_t *new_event)
{
    if (new_event == NULL)
        return failure(BAD_EVENT_BUFFER);
    event_t *existing_event = NULL;
    const edit_result_t result = get_event(module, pattern_no, pattern_index, track, &existing_event);
    if (!result.success)
        return result;
    *existing_event = *new_event;
    return result;
}

edit_result_t editor_set_sequence(module_t *module, const int *new_sequence, const int new_sequence_len)
{
    if (new_sequence == NULL)
        return failure(BAD_SEQUENCE_BUFFER);
    if (new_sequence_len <= 0)
        return failure(INVALID_SEQUENCE_LENGTH);
    for (int i = 0; i < new_sequence_len; i++) {
        if (new_sequence[i] < 0 || new_sequence[i] >= module->num_patterns)
            return failure(INVALID_PATTERN_NUMBER);
    }
    if (!module_set_sequence(module, new_sequence, new_sequence_len))
        return failure(MEMORY_ALLOCATION_FAILED);
    return EDIT_SUCCESS;
}

edit_result_t editor_create_pattern(module_t *module, const int pattern_length, int *new_pattern_no)
{
    if (pattern_length < 1 || pattern_length > MAX_PATTERN_LENGTH)
        return failure(INVALID_PATTERN_LENGTH);
    *new_pattern_no = module->num_patterns;
    if (!module_create_pattern(module, *new_pattern_no, pattern_length))
        return failure(MEMORY_ALLOCATION_FAILED);
    return EDIT_SUCCESS;
}

edit_result_t editor_delete_pattern(module_t *module, const int pattern_no)
{
    module_delete_pattern(module, pattern_no);
    return EDIT_SUCCESS;
}

edit_result_t editor_set_pattern_length(const module_t *module, const int pattern_no, const int pattern_length)
{
    if (pattern_length < 1 || pattern_length > MAX_PATTERN_LENGTH)
        return failure(INVALID_PATTERN_LENGTH);
    if (!module_set_pattern_length(module, pattern_no, pattern_length))
        return failure(MEMORY_ALLOCATION_FAILED);
    return EDIT_SUCCESS;
}

edit_result_t editor_update_instrument(
    module_t *module,
    const uint8_t instrument_index,
    const bool assigned,
    const char *name,
    const uint8_t default_volume,
    const int transpose,
    const bool repeats,
    const int repeat_offset,
    const int repeat_length,
    const int sample_index
) {
    instrument_t instrument = {0};
    snprintf(instrument.name, sizeof instrument.name, "%s", name);
    instrument.default_volume = default_volume;
    instrument.transpose = transpose;
    instrument.repeats = repeats;
    if (repeats)
    {
        instrument.repeat_offset = repeat_offset;
        instrument.repeat_length = repeat_length;
    }
    instrument.assigned = assigned;
    if (instrument.assigned)
    {
        instrument.sample_index = sample_index;
    }
    module_set_instrument(module, instrument_index, instrument);
    return EDIT_SUCCESS;
}

void editor_update_sample(const module_t *module, const int sample_index, const int base_note, const int fine_tuning)
{
    sample_t *sample = &module->samples[sample_index];
    sample->base_note = (uint8_t) base_note;
    sample->finetune = (int8_t) fine_tuning;
}

edit_result_t editor_load_sample(module_t *module, const char *filename, int *sample_index, sample_t *linked_sample)
{
    const load_sample_result_t load_result = load_sample(filename);
    if (!load_result.file_read)
        return failure(FILE_OPEN_FAILED);
    if (!load_result.file_valid)
        return failure(SAMPLE_LOAD_FAILED);
    if (!module_link_sample(module, load_result.sample_data, (int) load_result.sample_length, load_result.sample_rate, sample_index, linked_sample))
    {
        deallocate(MODULE, load_result.sample_data);
        return failure(SAMPLE_LINK_FAILED);
    }
    return EDIT_SUCCESS;
}

edit_result_t editor_set_module_title(module_t *module, const char *name, const char *author, const uint16_t default_pattern_length)
{
    module_set_name(module, name);
    module_set_author(module, author);
    module_set_default_pattern_length(module, default_pattern_length);
    return EDIT_SUCCESS;
}

edit_result_t editor_set_num_tracks(module_t *module, const uint32_t num_tracks, const bool init_new_tracks)
{
    if (num_tracks > module->track_capacity)
    {
        const uint32_t new_track_capacity = round_up_to_power_of_two(num_tracks);
        if (!module_adjust_track_capacity(module, new_track_capacity))
            return failure(ADJUST_TRACK_COUNT_FAILED);
    }
    module_set_num_tracks(module, num_tracks, init_new_tracks);
    return EDIT_SUCCESS;
}

static edit_result_t get_event(const module_t *module, const int pattern_no, const int pattern_index, const int track, event_t **event)
{
    *event = NULL;
    if (module == NULL)
        return failure(NO_MODULE_LOADED);
    if (pattern_no < 0 || pattern_no >= module->num_patterns)
        return failure(INVALID_PATTERN_NUMBER);
    if (track < 0 || track >= module->num_tracks)
        return failure(INVALID_TRACK_NUMBER);
    if (module->patterns == NULL)
        return failure(NO_PATTERN_DATA);
    const pattern_t pattern = module->patterns[pattern_no];
    if (pattern_index < 0 || pattern_index >= pattern.num_lines)
        return failure(INVALID_PATTERN_INDEX);
    *event = pattern.events + pattern_index * module->track_capacity + track;
    return EDIT_SUCCESS;
}

static edit_result_t failure(char *message)
{
    return (edit_result_t) {
        .success = false,
        .error_message = message,
    };
}
