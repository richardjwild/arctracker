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

#include <stdio.h>
#include <errno.h>
#include "loader.h"
#include "files.h"
#include "format_arctm.h"
#include "format_dskt.h"
#include "format_mod.h"
#include "format_musx.h"
#include "messages.h"
#include "audio_file/wav.h"
#include "io/error.h"
#include "memory/heap.h"

#define NUM_FORMATS 4

static const load_module_result_t FAILED_TO_READ_MODULE_FILE = {
    .file_read = false,
    .recognised_format = false,
    .module_loaded = false,
    .module = NULL,
};

static const load_module_result_t UNRECOGNISED_MODULE_FORMAT = {
    .file_read = true,
    .recognised_format = false,
    .module_loaded = false,
    .module = NULL,
};

static const load_module_result_t FAILED_TO_LOAD_MODULE = {
    .file_read = true,
    .recognised_format = true,
    .module_loaded = false,
    .module = NULL,
};

static const load_sample_result_t FAILED_TO_READ_SAMPLE_FILE = {
    .file_read = false,
    .file_valid = false,
    .sample_length = 0,
    .sample_data = NULL,
};

static format_t *known_formats(void);
static int16_t clamp_to_pcm16(float sample);
static load_module_result_t successfully_loaded_module(module_t *);
static load_sample_result_t successfully_loaded_sample(unsigned int length, float rate, float *data);

load_module_result_t load_module(const char *filename)
{
    FILE *file_pointer = file_open(filename, MODE_READ_BINARY);
    if (file_pointer == NULL)
    {
        return FAILED_TO_READ_MODULE_FILE;
    }
    const mapped_file_t file = load_file(file_pointer);
    fclose(file_pointer);
    if (has_error())
    {
        return FAILED_TO_READ_MODULE_FILE;
    }
    const format_t *formats = known_formats();
    for (int i = 0; i < NUM_FORMATS; i++)
    {
        const format_t format = formats[i];
        if (format.is_this_format(file)) {
            module_t *module = format.read_module(file);
            unmap_file(file);
            if (module == NULL) return FAILED_TO_LOAD_MODULE;
            return successfully_loaded_module(module);
        }
    }
    unmap_file(file);
    return UNRECOGNISED_MODULE_FORMAT;
}

bool save_module(const module_t *module, const char *filename, const format_t format)
{
    if (format.write_module == NULL)
    {
        error(SAVE_MODULE_NOT_SUPPORTED);
        return false;
    }
    char tmp_filename[MAX_FILE_PATH_LENGTH];
    snprintf(tmp_filename, sizeof tmp_filename, "%s.tmp", filename);
    FILE *file_pointer = file_open(tmp_filename, MODE_WRITE_BINARY);
    if (file_pointer == NULL)
    {
        system_error(errno);
        return false;
    }
    bool ok = format.write_module(module, file_pointer);
    if (fclose(file_pointer) != 0)
    {
        system_error(errno);
        ok = false;
    }
    if (!ok)
    {
        remove(tmp_filename);
        return false;
    }
    if (!file_replace(tmp_filename, filename))
    {
        remove(tmp_filename);
        return false;
    }
    return ok;
}

load_sample_result_t load_sample(const char *filename)
{
    FILE *file_pointer = file_open(filename, MODE_READ_BINARY);
    if (file_pointer == NULL)
    {
        return FAILED_TO_READ_SAMPLE_FILE;
    }
    const mapped_file_t file = load_file(file_pointer);
    fclose(file_pointer);
    if (has_error())
    {
        return FAILED_TO_READ_SAMPLE_FILE;
    }
    const audio_t audio_data = wav_read_audio(file.addr, file.size);
    unmap_file(file);
    if (has_error())
    {
        return FAILED_TO_READ_SAMPLE_FILE;
    }
    return successfully_loaded_sample(audio_data.frames, (float) audio_data.sample_rate, audio_data.audio_data);
}

bool export_sample(const module_t *module, const int instrument_index, const char *filename)
{
    const int sample_index = module->instruments[instrument_index].sample_index;
    const sample_t sample = module->samples[sample_index];
    uint8_t *sample_data_pcm16 = allocate_array(MAIN, sizeof(uint8_t) * 2, sample.sample_length);
    if (sample_data_pcm16 == NULL)
    {
        error(MEMORY_ALLOCATION_FAILED);
        return false;
    }
    int byte_offset = 0;
    for (int frame = 0; frame < sample.sample_length; frame++)
    {
        const int16_t pcm = clamp_to_pcm16(sample.sample_data[frame]);
        sample_data_pcm16[byte_offset++] = pcm & 0xff;
        sample_data_pcm16[byte_offset++] = pcm >> 8;
    }
    const wav_pcm16_t to_write = {
        .sample_rate = (int) sample.sample_rate,
        .channels = 1,
        .bits_per_sample = 16,
        .frames = sample.sample_length,
        .pcm16 = (int16_t *) sample_data_pcm16,
    };
    const bool ok = wav_write_pcm16(filename, &to_write);
    deallocate(MAIN, sample_data_pcm16);
    return ok;
}

static format_t *known_formats(void)
{
    static format_t formats[NUM_FORMATS];
    formats[0] = format_arctm();
    formats[1] = format_musx();
    formats[2] = format_dskt();
    formats[3] = format_mod();
    return formats;
}

static int16_t clamp_to_pcm16(const float sample)
{
    if (sample <= -1.0f) return INT16_MIN;
    if (sample >= 1.0f) return INT16_MAX;
    return (int16_t)(sample * INT16_MAX);
}

static load_module_result_t successfully_loaded_module(module_t *module)
{
    return (load_module_result_t) {
        .file_read = true,
        .recognised_format = true,
        .module_loaded = true,
        .module = module,
    };
}

static load_sample_result_t successfully_loaded_sample(const unsigned int length, const float rate, float *data)
{
    return (load_sample_result_t) {
        .file_read = true,
        .file_valid = true,
        .sample_length = length,
        .sample_rate = rate,
        .sample_data = data,
    };
}
