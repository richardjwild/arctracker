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

#ifndef ARCTRACKER_QUEUE_H
#define ARCTRACKER_QUEUE_H

#include <stdatomic.h>
#include <stdbool.h>
#include "concurrency/mutexes.h"
#include "player_command.h"

#define CMD_QUEUE_SIZE 64

typedef struct {
    player_command_t buffer[CMD_QUEUE_SIZE];
    atomic_int head;
    atomic_int tail;
    arc_mutex_t producer_mutex;
} player_command_queue_t;

player_command_queue_t *command_queue_init(void);

bool command_queue_add(player_command_queue_t *queue, player_command_t command_in);

bool command_queue_read(player_command_queue_t *queue, player_command_t *command_out);

void command_queue_destroy(player_command_queue_t *queue);

#endif //ARCTRACKER_QUEUE_H
