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

#ifndef ARCTRACKER_ENGINE_FRACTION_H
#define ARCTRACKER_ENGINE_FRACTION_H

typedef struct {
    int numerator;
    int denominator;
    int whole_part;
} fraction_t;

fraction_t fraction_create(int numerator, int denominator);

fraction_t fraction_accumulate(fraction_t fraction, int numerator_to_add);

int fraction_whole_part(fraction_t fraction);

int fraction_remainder(fraction_t fraction);

#endif //ARCTRACKER_ENGINE_FRACTION_H
