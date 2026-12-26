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

#ifndef ARCTRACKER_ENGINE_THREADS_H
#define ARCTRACKER_ENGINE_THREADS_H

#include <stdbool.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <pthread.h>
#endif

typedef struct {
#ifdef _WIN32
    HANDLE native;
#else
    pthread_t native;
#endif
} arc_thread_t;

typedef void (*arc_thread_fn)(void *);

bool arc_thread_create(arc_thread_t *thread, arc_thread_fn start_routine, void *arg);
void arc_thread_join(arc_thread_t *thread);

#endif //ARCTRACKER_ENGINE_THREADS_H
