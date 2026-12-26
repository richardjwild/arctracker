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

#include "period.h"
#include <assert.h>
#include <math.h>
#include "io/error.h"

static float periods[1 + HIGHEST_NOTE - LOWEST_NOTE];

void periods_init(const double base_period)
{
    for (int i = LOWEST_NOTE; i <= HIGHEST_NOTE; i++)
    {
        const double period = base_period / pow(2.0, (double) i / 12.0);
        periods[i] = (float) period;
    }
}

bool note_out_of_range(const int note)
{
    return note < LOWEST_NOTE || note > HIGHEST_NOTE;
}

float period_for_note(const int note, const double fine_tuning)
{
    assert(!note_out_of_range(note));
    return periods[note] * (float) fine_tuning;
}

float nearest_note_period(const float period, const double fine_tuning)
{
    float nearest_period = period_for_note(LOWEST_NOTE, fine_tuning);
    float nearest_distance = fabsf(period - nearest_period);
    for (int note = LOWEST_NOTE + 1; note <= HIGHEST_NOTE; note++)
    {
        const float candidate = period_for_note(note, fine_tuning);
        const float distance = fabsf(period - candidate);
        if (distance < nearest_distance)
        {
            nearest_period = candidate;
            nearest_distance = distance;
        }
    }
    return nearest_period;
}
