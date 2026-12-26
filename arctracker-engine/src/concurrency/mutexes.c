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

#include "mutexes.h"

#ifdef _WIN32

bool arc_mutex_init(arc_mutex_t *mutex)
{
    InitializeCriticalSection(&mutex->native);
    return true;
}

void arc_mutex_lock(arc_mutex_t *mutex)
{
    EnterCriticalSection(&mutex->native);
}

void arc_mutex_unlock(arc_mutex_t *mutex)
{
    LeaveCriticalSection(&mutex->native);
}

void arc_mutex_destroy(arc_mutex_t *mutex)
{
    DeleteCriticalSection(&mutex->native);
}

#else

bool arc_mutex_init(arc_mutex_t *mutex)
{
    return pthread_mutex_init(&mutex->native, NULL) == 0;
}

void arc_mutex_lock(arc_mutex_t *mutex)
{
    pthread_mutex_lock(&mutex->native);
}

void arc_mutex_unlock(arc_mutex_t *mutex)
{
    pthread_mutex_unlock(&mutex->native);
}

void arc_mutex_destroy(arc_mutex_t *mutex)
{
    pthread_mutex_destroy(&mutex->native);
}

#endif