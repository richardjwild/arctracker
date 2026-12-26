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

#ifndef ARCTRACKER_CLOCK_H
#define ARCTRACKER_CLOCK_H

#include <stdbool.h>
#include "tempo.h"
#include "fraction/fraction.h"

typedef struct {
    int sample_rate;
    int ticks_per_second;
    fraction_t sample_fraction;
} audio_accumulator_t;

typedef struct {
    bool just_started;
    int ticks;
    int ticks_per_event;
    int event_delay;
} event_scheduler_t;

typedef struct {
    audio_accumulator_t audio_accumulator;
    event_scheduler_t event_scheduler;
} tick_scheduler_t;

tick_scheduler_t tick_scheduler_create(tempo_t tempo, double sample_rate_in);

void tick_scheduler_set_sample_rate(tick_scheduler_t *, double sample_rate_in);

void tick_scheduler_set_tempo(tick_scheduler_t *, tempo_t);

void tick_scheduler_set_ticks_per_second(tick_scheduler_t *tick_scheduler, int new_ticks_per_second);

void tick_scheduler_restart(tick_scheduler_t *);

int tick_scheduler_samples_next_tick(audio_accumulator_t *);

void tick_scheduler_advance_tick(event_scheduler_t *);

bool tick_scheduler_is_new_event(const event_scheduler_t *);

bool tick_scheduler_just_started(const event_scheduler_t *);

#endif //ARCTRACKER_CLOCK_H
