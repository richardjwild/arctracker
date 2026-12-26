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

#ifndef ARCTRACKER_ENGINE_MIDI_H
#define ARCTRACKER_ENGINE_MIDI_H

#include <stdbool.h>
#include "arctracker.h"

#define MAX_MIDI_DEVICE_NAME_LEN 128

typedef struct midi_handle midi_subsystem_t;

typedef struct {
    char name[MAX_MIDI_DEVICE_NAME_LEN];
} midi_device_info_t;

midi_subsystem_t *midi_initialise(midi_command_queue_t *midi_queue);

bool midi_get_device_count(const midi_subsystem_t *midi, unsigned int *count);

bool midi_get_devices(const midi_subsystem_t *midi, midi_device_info_t *device_info, unsigned int requested_count);

bool midi_use_device(midi_subsystem_t *midi, const char *requested_name);

void midi_set_playback_channel(midi_subsystem_t *midi, int channel);

void midi_set_playback_instrument(midi_subsystem_t *midi, uint8_t instrument);

void keyboard_note_on(const midi_subsystem_t *midi, int note);

void midi_destroy(midi_subsystem_t *midi);

#endif //ARCTRACKER_ENGINE_MIDI_H
