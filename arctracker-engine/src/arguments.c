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

#include <stddef.h>
#include <memory.h>
#include <stdio.h>
#include "arguments.h"
#include "arctracker-console.h"
#include "io/error.h"
#include "memory/heap.h"

static const char *ARG_HELP = "--help";
static const char *ARG_HELP_S = "-h";
static const char *ARG_OUTPUT = "--output=";
static const char *ARG_OUTPUT_S = "-o";

static const char *USAGE_MESSAGE =
        "Usage: arctracker [options] <modfile>\n"
        "\n"
        "Options are:\n"
        "\n"
        "\t-h or --help\n"
        "\t-o<output file> or --output=<output file>\n"
        "\nArctracker version: " VERSION "\n"
        "\n";

args_t read_configuration(const int p_argc, char *p_argv[])
{
    args_t config = {
        .mod_filename = {NULL, NULL, NULL},
        .mod_count = 0,
        .bounce = false,
        .output_filename = NULL,
    };
    if (p_argc > 1)
    {
        for (int i = 1; i < p_argc && config.mod_count < 3; i++)
        {
            if (!handle_argument(&config, p_argv[i]))
            {
                config.mod_filename[config.mod_count] = p_argv[i];
                config.mod_count ++;
            }
        }
    }
    if (config.mod_count == 0)
    {
        error(USAGE_MESSAGE);
    }
    return config;
}

static bool matches(const char *arg, const char *long_form, const char *short_form)
{
    return strncmp(arg, long_form, strlen(long_form)) == 0
           || strncmp(arg, short_form, strlen(short_form)) == 0;
}

static const char *arg_value(const char *arg, const char *long_form, const char *short_form)
{
    if (strncmp(arg, long_form, strlen(long_form)) == 0)
    {
        return arg + strlen(long_form);
    }
    return arg + strlen(short_form);
}

bool handle_argument(args_t *config, const char *arg)
{
    if (matches(arg, ARG_HELP, ARG_HELP_S))
    {
        printf("%s", USAGE_MESSAGE);
        exit(EXIT_SUCCESS);
    }
    if (matches(arg, ARG_OUTPUT, ARG_OUTPUT_S))
    {
        const char *value = arg_value(arg, ARG_OUTPUT, ARG_OUTPUT_S);
        config->output_filename = (char *) value;
        config->bounce = true;
        return true;
    }
    return false;
}
