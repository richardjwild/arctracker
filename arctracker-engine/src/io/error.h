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

#ifndef ARCTRACKER_ERROR_H
#define ARCTRACKER_ERROR_H

#include <stdbool.h>

#ifdef _WIN32

#include <windows.h>

void windows_error(DWORD error);

#endif

void error(const char *error_message_p);

void error_with_detail(const char *error_message_p, const char *detail);

void system_error(int system_errno);

bool has_error(void);

char *get_error_message(void);

void clear_error_state(void);

#endif // ARCTRACKER_ERROR_H
