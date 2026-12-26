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

#ifndef ARCTRACKER_READ_MOD_H
#define ARCTRACKER_READ_MOD_H

#include <stdio.h>
#include "player/module.h"
#include "files.h"

typedef struct {
    bool (*is_this_format)(mapped_file_t);
    module_t *(*read_module)(mapped_file_t);
    bool (*write_module)(const module_t *, FILE *);
} format_t;

typedef struct {
    bool file_read;
    bool recognised_format;
    bool module_loaded;
    module_t *module;
} load_module_result_t;

typedef struct {
    bool file_read;
    bool file_valid;
    unsigned int sample_length;
    float sample_rate;
    float *sample_data;
} load_sample_result_t;

load_module_result_t load_module(const char *filename);

bool save_module(const module_t *module, const char *filename, format_t format);

load_sample_result_t load_sample(const char *filename);

bool export_sample(const module_t *module, int instrument_index, const char *filename);

#endif //ARCTRACKER_READ_MOD_H
