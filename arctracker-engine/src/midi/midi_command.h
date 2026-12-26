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

#ifndef ARCTRACKER_ENGINE_MIDI_COMMAND_H
#define ARCTRACKER_ENGINE_MIDI_COMMAND_H

#include <stdint.h>

typedef enum { NOTE_ON, NOTE_OFF } midi_cmd_type_t;

typedef struct {
    int track;
    uint8_t instrument_no;
    int note;
    uint8_t velocity;
    bool is_keyboard;
} midi_note_on_command_t;

typedef struct {
    int track;
    uint8_t instrument_no;
} midi_note_off_command_t;

typedef union {
    midi_note_on_command_t note_on;
    midi_note_off_command_t note_off;
} midi_command_data_t;

typedef struct midi_command {
    midi_cmd_type_t cmd_type;
    midi_command_data_t data;
} midi_command_t;

#endif //ARCTRACKER_ENGINE_MIDI_COMMAND_H
