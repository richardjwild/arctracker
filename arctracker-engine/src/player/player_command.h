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
    MIDI_NOTE_ON = 2, // Unused now.
    MIDI_NOTE_OFF = 3, // Unused now.
    KEYBOARD_NOTE_ON = 4, // Unused now.
    KEYBOARD_NOTE_OFF = 5, // Unused now.
    TOGGLE_LOOP = 6,
    SET_MASTER_GAIN = 7,
    TRACK_MUTE_STATE_CHANGED = 8,
    INSTRUMENT_UPDATED = 9,
    PLAYBACK_POLICY_UPDATED = 10,
    INITIAL_BPM_CHANGED = 11,
    INITIAL_PANNING_CHANGED = 12,
    SILENCE_ALL_AUDIO = 13,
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
    uint8_t track;
} track_panning_command_t;

typedef union {
    no_data_command_t no_data;
    seek_command_t seek;
    master_gain_command_t master_gain;
    track_mute_command_t track_mute;
    instrument_updated_command_t instrument_updated;
    track_panning_command_t track_panning;
} player_command_data_t;

typedef struct player_command {
    cmd_type_t cmd_type;
    player_command_data_t data;
} player_command_t;

#endif //ARCTRACKER_PLAYER_COMMAND_H
