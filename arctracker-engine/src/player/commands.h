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

#ifndef ARCTRACKER_EFFECTS_H
#define ARCTRACKER_EFFECTS_H

#include "player.h"

void process_track_event_commands(const event_t *event, const player_instrument_t *instrument, player_track_t *track);

void process_global_event_commands(const event_t *events, int num_tracks, player_t *player);

bool is_tone_portamento(const event_t *event);

uint8_t get_note_delay(const event_t *);

uint8_t get_sample_slice(const event_t *, const effect_memory_t *);

void update_effect_memories(const event_t *event, effect_memory_t *memory);

#endif //ARCTRACKER_EFFECTS_H
