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

#ifndef ARCTRACKER_ENGINE_UI_EVENT_QUEUE_H
#define ARCTRACKER_ENGINE_UI_EVENT_QUEUE_H

#include <stdatomic.h>
#include <stdbool.h>
#include "player_event.h"

#define EVENT_QUEUE_SIZE 20

typedef struct {
    player_event_t buffer[EVENT_QUEUE_SIZE];
    atomic_uint head;
    atomic_uint tail;
} player_event_queue_t;

player_event_queue_t *event_queue_init(void);

bool event_queue_add(player_event_queue_t *queue, player_event_t event_in);

bool event_queue_read(player_event_queue_t *queue, player_event_t *event_out);

void event_queue_destroy(player_event_queue_t *queue);

#endif //ARCTRACKER_ENGINE_UI_EVENT_QUEUE_H
