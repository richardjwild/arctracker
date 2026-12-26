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

#ifndef ARCTRACKER_ENGINE_MIDI_CMD_QUEUE_H
#define ARCTRACKER_ENGINE_MIDI_CMD_QUEUE_H

#include <stdatomic.h>
#include <stdbool.h>
#include "concurrency/mutexes.h"
#include "midi_command.h"

#define MIDI_CMD_QUEUE_SIZE 64

typedef struct {
    midi_command_t buffer[MIDI_CMD_QUEUE_SIZE];
    atomic_int head;
    atomic_int tail;
    arc_mutex_t producer_mutex;
} midi_command_queue_t;

midi_command_queue_t *midi_queue_init(void);

bool midi_queue_add(midi_command_queue_t *queue, midi_command_t command_in);

bool midi_queue_read(midi_command_queue_t *queue, midi_command_t *command_out);

void midi_queue_destroy(midi_command_queue_t *queue);

#endif //ARCTRACKER_ENGINE_MIDI_CMD_QUEUE_H
