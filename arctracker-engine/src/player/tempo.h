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

#ifndef ARCTRACKER_ENGINE_TEMPO_H
#define ARCTRACKER_ENGINE_TEMPO_H

#define MIN_BPM 33

typedef struct {
    float actual_bpm;
    int ticks_per_event;
    int ticks_per_second;
} tempo_t;

void calculate_tempo(tempo_t *tempo_array, int lines_per_beat, int max_bpm);

#endif //ARCTRACKER_ENGINE_TEMPO_H
