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

#include "error.h"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_ERROR_MESSAGE_LENGTH 256

static bool error_occurred = false;
static char error_message[MAX_ERROR_MESSAGE_LENGTH];
static void decode_error_message(int, char *, size_t);

#ifdef _WIN32
#include <windows.h>

void windows_error(DWORD error)
{
    wchar_t message[512];
    DWORD length = FormatMessageW(
        FORMAT_MESSAGE_FROM_SYSTEM |
        FORMAT_MESSAGE_IGNORE_INSERTS,
        NULL,
        error,
        0,
        message,
        sizeof message / sizeof message[0],
        NULL
    );
    if (length == 0)
    {
        snprintf(error_message, sizeof(error_message), "Unknown error %lu", (unsigned long) error);
        return;
    }
    snprintf(error_message, sizeof(error_message), "%ls\n", message);
}

#endif

void error(const char *error_message_p)
{
    snprintf(error_message, sizeof(error_message), "%s", error_message_p);
    error_occurred = true;
}

void error_with_detail(const char *error_message_p, const char *detail)
{
    snprintf(error_message, sizeof(error_message), "%s [%s]", error_message_p, detail);
    error_occurred = true;
}

void system_error(const int system_errno)
{
    decode_error_message(system_errno, error_message, sizeof(error_message));
    error_occurred = true;
}

bool has_error(void)
{
    return error_occurred;
}

char *get_error_message(void)
{
    return error_message;
}

void clear_error_state(void)
{
    error_occurred = false;
    error_message[0] = '\0';
}

static void decode_error_message(const int error_number, char *buffer, const size_t buffer_size)
{
#ifdef _WIN32
    strerror_s(buffer, buffer_size, error_number);
#else
    snprintf(buffer, buffer_size, "%s", strerror(error_number));
#endif
}
