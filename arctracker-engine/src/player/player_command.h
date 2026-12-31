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

#ifndef ARCTRACKER_PLAYER_COMMAND_H
#define ARCTRACKER_PLAYER_COMMAND_H

#include <stdint.h>

typedef enum cmd_type {
    TOGGLE_PLAY = 0,
    SEEK = 1,
    TOGGLE_LOOP = 2,
    SET_MASTER_GAIN = 3,
    TRACK_MUTE_STATE_CHANGED = 4,
    INSTRUMENT_UPDATED = 5,
    PLAYBACK_POLICY_UPDATED = 6,
    INITIAL_BPM_CHANGED = 7,
    INITIAL_PANNING_CHANGED = 8,
    SILENCE_ALL_AUDIO = 9,
    PATTERN_LENGTH_CHANGED = 10,
} cmd_type_t;

typedef struct {
    uint8_t unused;
} no_data_command_t;

typedef struct {
    int new_sequence_pos;
    int new_pattern_pos;
} seek_command_t;

typedef struct {
    float master_gain;
} master_gain_command_t;

typedef struct {
    int track;
} track_mute_command_t;

typedef struct {
    int instrument_no;
} instrument_updated_command_t;

typedef struct {
    int pattern_no;
} pattern_length_changed_command_t;

typedef struct {
    uint8_t track;
} track_panning_command_t;

typedef union {
    no_data_command_t no_data;
    seek_command_t seek;
    master_gain_command_t master_gain;
    track_mute_command_t track_mute;
    instrument_updated_command_t instrument_updated;
    track_panning_command_t track_panning;
    pattern_length_changed_command_t pattern_length_changed;
} player_command_data_t;

typedef struct player_command {
    cmd_type_t cmd_type;
    player_command_data_t data;
} player_command_t;

#endif //ARCTRACKER_PLAYER_COMMAND_H
