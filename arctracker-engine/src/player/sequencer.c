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

#include "sequencer.h"

static const looping_state_t NOT_LOOPING = {
    .looping = false,
};

static const sequence_jump_t NO_SEQUENCE_JUMP = {
    .commanded = false,
};

static const pattern_break_t NO_PATTERN_BREAK = {
    .commanded = false,
};

static bool end_of_sequence(const sequence_t *);
static void advance_sequence_index(sequence_t *);
static bool end_of_pattern(const sequence_t *);
static bool end_of_loop(const sequence_t *);
static void advance_pattern_event(sequence_t *, bool *);
static void execute_commanded_pattern_entry(sequence_t *);
static bool jump_permitted(int, const sequence_t *);

sequence_t sequencer_initialise(const module_t *module)
{
    return (sequence_t) {
        .sequence = module->sequence,
        .tune_length = module->sequence_length,
        .patterns = module->patterns,
        .sequence_index = 0,
        .pattern_index = 0,
        .looping_state = NOT_LOOPING,
        .sequence_jump = NO_SEQUENCE_JUMP,
        .pattern_break = NO_PATTERN_BREAK,
        .jumped_back = false,
        .restart_position = module->restart_position,
    };
}

sequence_t sequencer_reinitialise(const module_t *module, const sequence_t *old_sequence)
{
    sequence_t sequence = (sequence_t) {
        .sequence = module->sequence,
        .tune_length = module->sequence_length,
        .patterns = module->patterns,
        .sequence_index = old_sequence->sequence_index,
        .pattern_index = 0,
        .looping_state = old_sequence->looping_state,
        .sequence_jump = NO_SEQUENCE_JUMP,
        .pattern_break = NO_PATTERN_BREAK,
        .jumped_back = false,
    };
    if (sequence.sequence_index >= sequence.tune_length)
        sequence.sequence_index = sequence.tune_length - 1;
    return sequence;
}

void sequencer_advance(sequence_t *sequence, bool *pattern_entered)
{
    if ((sequence->sequence_jump.commanded || sequence->pattern_break.commanded) && !sequence->looping_state.looping)
    {
        execute_commanded_pattern_entry(sequence);
        *pattern_entered = true;
    }
    else
        advance_pattern_event(sequence, pattern_entered);
}

void sequencer_set_next_sequence_index(sequence_t *sequence, const int sequence_index)
{
    if (jump_permitted(sequence_index, sequence))
    {
        sequence->sequence_jump.commanded = true;
        sequence->sequence_jump.sequence_index = sequence_index;
    }
}

void sequencer_set_whole_pattern_loop(sequence_t *sequence)
{
    const int current_sequence_index = sequence->sequence_index;
    const int current_pattern = sequence->sequence[current_sequence_index];
    const int last_pattern_index = sequence->patterns[current_pattern].num_lines - 1;
    sequencer_set_loop(sequence, 0, last_pattern_index, true);
}

void sequencer_set_loop(sequence_t *sequence, const int start_index, const int end_index, const bool commanded_by_ui)
{
    sequence->looping_state.looping = true;
    sequence->looping_state.sequence_index = sequence->sequence_index;
    sequence->looping_state.start_pattern_index = start_index;
    sequence->looping_state.end_pattern_index = end_index;
    sequence->looping_state.commanded_by_ui = commanded_by_ui;
}

void sequencer_clear_loop(sequence_t *sequence)
{
    sequence->looping_state = NOT_LOOPING;
}

void sequencer_clear_pattern_break(sequence_t *sequence)
{
    sequence->pattern_break.commanded = false;
    sequence->pattern_break.pattern_index = 0;
}

void sequencer_clear_sequence_jump(sequence_t *sequence)
{
    sequence->sequence_jump.commanded = false;
    sequence->sequence_jump.sequence_index = 0;
}

void sequencer_break_pattern(sequence_t *sequence, const int entry_pattern_index)
{
    if (sequence->looping_state.looping && sequence->looping_state.commanded_by_ui)
    {
        // The sequence should not advance because we are in a loop commanded by the UI, but we also do not want the
        // playhead to progress past the break command. So we set the end of the loop to location of the pattern break.
        sequence->looping_state.end_pattern_index = sequence->pattern_index;
        return;
    }
    sequence->pattern_break.commanded = true;
    sequence->pattern_break.pattern_index = entry_pattern_index;
}

void sequencer_seek(sequence_t *sequence, const int sequence_index, const int pattern_index)
{
    sequence->sequence_index = sequence_index;
    sequence->pattern_index = pattern_index;
}

static void advance_sequence_index(sequence_t *sequence)
{
    sequence->sequence_index += 1;
    if (end_of_sequence(sequence))
    {
        sequence->sequence_index = sequence->restart_position;
        sequence->jumped_back = true;
    }
    sequence->pattern_index = 0;
}

static bool end_of_sequence(const sequence_t *sequence)
{
    return sequence->sequence_index == sequence->tune_length;
}

static void advance_pattern_event(sequence_t *sequence, bool *pattern_entered)
{
    if (sequence->looping_state.looping && end_of_loop(sequence))
    {
        sequence->pattern_index = sequence->looping_state.start_pattern_index;
        return;
    }
    sequence->pattern_index += 1;
    if (end_of_pattern(sequence))
    {
        advance_sequence_index(sequence);
        *pattern_entered = true;
    }
}

static bool end_of_pattern(const sequence_t *sequence)
{
    const int current_pattern = sequence->sequence[sequence->sequence_index];
    const int pattern_length = sequence->patterns[current_pattern].num_lines;
    return sequence->pattern_index == pattern_length;
}

static bool end_of_loop(const sequence_t *sequence)
{
    return sequence->pattern_index == sequence->looping_state.end_pattern_index;
}

static void execute_commanded_pattern_entry(sequence_t *sequence)
{
    const int old_sequence_index = sequence->sequence_index;
    if (sequence->sequence_jump.commanded && jump_permitted(sequence->sequence_jump.sequence_index, sequence))
    {
        sequence->sequence_index = sequence->sequence_jump.sequence_index;
    }
    else
    {
        sequence->sequence_index += 1;
        if (end_of_sequence(sequence)) sequence->sequence_index = sequence->restart_position;
    }
    sequence->pattern_index = sequence->pattern_break.pattern_index;
    sequence->sequence_jump.commanded = false;
    sequence->pattern_break.commanded = false;
    if (sequence->sequence_index <= old_sequence_index)
    {
        sequence->jumped_back = true;
    }
}

static bool jump_permitted(const int sequence_index, const sequence_t *sequence)
{
    return sequence_index < sequence->tune_length;
}
