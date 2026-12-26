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

#ifndef ARCTRACKER_HEAP_H
#define ARCTRACKER_HEAP_H

#include <stdlib.h>

#define RESOURCE_GROUP_COUNT 4

typedef enum {
    MAIN = 0, MODULE = 1, PLAYER = 2, AUDIO = 3
} resource_group_t;

void *allocate_array(resource_group_t, unsigned int no_elements, size_t element_size);

void *reallocate_array(resource_group_t resource_group, void *array_before, unsigned int no_elements, size_t element_size);

void deallocate(resource_group_t, void *);

int resource_count_for(resource_group_t);

#endif // ARCTRACKER_HEAP_H
