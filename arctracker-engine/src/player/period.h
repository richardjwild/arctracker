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

#ifndef ARCTRACKER_PERIOD_H
#define ARCTRACKER_PERIOD_H

#include <stdbool.h>

#define PERIOD_MAX 1712.0
#define PERIOD_MIN 50.0
#define LOWEST_NOTE 0
#define HIGHEST_NOTE 61

void periods_init(double base_period);

bool note_out_of_range(int note);

float period_for_note(int note, double fine_tuning);

float nearest_note_period(float period, double fine_tuning);

#endif //ARCTRACKER_PERIOD_H
