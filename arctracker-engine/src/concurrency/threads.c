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

#include "threads.h"
#include "io/error.h"
#include "memory/heap.h"
#include "messages.h"
#include <string.h>

#ifdef _WIN32
#include <process.h>
#endif

typedef struct {
    arc_thread_fn start_routine;
    void *arg;
} thread_context_t;

static thread_context_t *make_context(const arc_thread_fn start_routine, void *arg)
{
    thread_context_t *context = allocate_array(MAIN, 1, sizeof(*context));
    if (context != NULL)
    {
        context->start_routine = start_routine;
        context->arg = arg;
    }
    return context;
}

#ifdef _WIN32

static unsigned __stdcall thread_entry(void *arg)
{
    thread_context_t *context = arg;
    arc_thread_fn start_routine = context->start_routine;
    void *user_arg = context->arg;
    deallocate(MAIN, context);
    start_routine(user_arg);
    return 0;
}

bool arc_thread_create(arc_thread_t *thread, arc_thread_fn start_routine, void *arg)
{
    thread_context_t *context = make_context(start_routine, arg);
    if (context == NULL)
    {
        error(UNABLE_TO_CREATE_THREAD_CONTEXT);
        return false;
    }
    uintptr_t handle = _beginthreadex(NULL, 0, thread_entry, context, 0, NULL);
    if (handle == 0)
    {
        deallocate(MAIN, context);
        error(THREAD_CREATE_FAILED);
        return false;
    }
    thread->native = (HANDLE)handle;
    return true;
}

void arc_thread_join(arc_thread_t *thread)
{
    WaitForSingleObject(thread->native, INFINITE);
    CloseHandle(thread->native);
    thread->native = NULL;
}

#else

static void *thread_entry(void *arg)
{
    thread_context_t *context = arg;
    const arc_thread_fn start_routine = context->start_routine;
    void *user_arg = context->arg;
    deallocate(MAIN, context);
    start_routine(user_arg);
    return NULL;
}

bool arc_thread_create(arc_thread_t *thread, const arc_thread_fn start_routine, void *arg)
{
    thread_context_t *context = make_context(start_routine, arg);
    if (context == NULL)
    {
        error(UNABLE_TO_CREATE_THREAD_CONTEXT);
        return false;
    }
    const int err = pthread_create(&thread->native, NULL, thread_entry, context);
    if (err != 0)
    {
        deallocate(MAIN, context);
        error(strerror(err));
        return false;
    }
    return true;
}

void arc_thread_join(arc_thread_t *thread)
{
    pthread_join(thread->native, NULL);
}

#endif