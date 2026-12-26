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

#ifndef ARCTRACKER_ENGINE_UI_EVENT_H
#define ARCTRACKER_ENGINE_UI_EVENT_H

#define ERROR_MESSAGE_MAX_LENGTH 256

typedef enum player_event_type {
    PLAYER_ERROR = 0,
    USER_MIDI_NOTE_ON = 1,
} player_event_type_t;

typedef struct {
    char error_message[ERROR_MESSAGE_MAX_LENGTH];
} player_error_event_data_t;

typedef struct {
    int midi_note;
} player_midi_note_event_t;

typedef union {
    player_error_event_data_t player_error;
    player_midi_note_event_t midi_note;
} player_event_data_t;

typedef struct player_event {
    player_event_type_t type;
    player_event_data_t data;
} player_event_t;

#endif //ARCTRACKER_ENGINE_UI_EVENT_H
