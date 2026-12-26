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
#include "midi.h"
#include <string.h>
#include "messages.h"
#include "io/error.h"
#include "lib/libarctracker.h"
#include "memory/heap.h"

#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wstrict-prototypes"
#endif

#include <rtmidi_c.h>

#if defined(__clang__)
#pragma clang diagnostic pop
#endif

typedef struct {
    atomic_uchar selected_instrument;
    atomic_int selected_channel;
} note_input_state_t;

typedef struct midi_handle {
    RtMidiInPtr midi_in;
    midi_command_queue_t *midi_queue;
    note_input_state_t note_input;
    bool callback_set;
} midi_subsystem_t;

static const int PORT_NOT_FOUND = -1;
static const unsigned char MIDI_CHAN_1_NOTE_ON = 0x90;
static const unsigned char MIDI_CHAN_1_NOTE_OFF = 0x80;

static void handle_message(double, const unsigned char *, size_t, void *);

midi_subsystem_t *midi_initialise(midi_command_queue_t *midi_queue)
{
    midi_subsystem_t *midi = allocate_array(MAIN, sizeof(midi_subsystem_t), 1);
    if (midi == NULL)
    {
        error(MEMORY_ALLOCATION_FAILED);
        return NULL;
    }
    // ReSharper disable once CppLocalVariableMayBeConst
    RtMidiInPtr midi_in = rtmidi_in_create_default();
    if (midi_in == NULL || !midi_in->ok)
    {
        if (midi_in)
        {
            fprintf(stderr, "Failed to initialise MIDI: %s\n", midi_in->msg);
            rtmidi_in_free(midi_in);
            midi_in = NULL;
        }
        else
        {
            fprintf(stderr, "Failed to initialise MIDI\n");
        }
    }
    midi->midi_in = midi_in;
    midi->midi_queue = midi_queue;
    midi->callback_set = false;
    return midi;
}

bool midi_get_device_count(const midi_subsystem_t *midi, unsigned int *count)
{
    if (midi->midi_in == NULL)
    {
        *count = 0;
        return true;
    }
    *count = rtmidi_get_port_count(midi->midi_in);
    if (!midi->midi_in->ok)
    {
        error(midi->midi_in->msg);
        return false;
    }
    return true;
}

bool midi_get_devices(const midi_subsystem_t *midi, midi_device_info_t *device_info, const unsigned int requested_count)
{
    if (requested_count == 0 || midi->midi_in == NULL) return true;
    const unsigned int device_count = rtmidi_get_port_count(midi->midi_in);
    if (!midi->midi_in->ok)
    {
        error(midi->midi_in->msg);
        return false;
    }
    for (unsigned int i = 0; i < device_count && i < requested_count; i++)
    {
        int name_length = MAX_MIDI_DEVICE_NAME_LEN;
        rtmidi_get_port_name(midi->midi_in, i, device_info[i].name, &name_length);
        if (!midi->midi_in->ok)
        {
            error(midi->midi_in->msg);
            return false;
        }
        device_info[i].name[MAX_MIDI_DEVICE_NAME_LEN - 1] = '\0';
    }
    return true;
}

bool midi_use_device(midi_subsystem_t *midi, const char *requested_name)
{
    if (midi->midi_in == NULL) return true;
    const unsigned int device_count = rtmidi_get_port_count(midi->midi_in);
    if (!midi->midi_in->ok)
    {
        error(midi->midi_in->msg);
        return false;
    }
    int requested_port = PORT_NOT_FOUND;
    for (unsigned int candidate_port = 0; requested_port == PORT_NOT_FOUND && candidate_port < device_count; candidate_port++)
    {
        char name[MAX_MIDI_DEVICE_NAME_LEN];
        int name_length = MAX_MIDI_DEVICE_NAME_LEN;
        rtmidi_get_port_name(midi->midi_in, candidate_port, name, &name_length);
        if (!midi->midi_in->ok)
        {
            error(midi->midi_in->msg);
            return false;
        }
        if (strncmp(requested_name, name, MAX_MIDI_DEVICE_NAME_LEN) == 0)
        {
            requested_port = (int) candidate_port;
        }
    }
    if (requested_port == PORT_NOT_FOUND)
    {
        error(MIDI_DEVICE_UNAVAILABLE);
        return false;
    }
    //
    // Now we know the requested port is available. Cancel any existing callbacks.
    //
    rtmidi_in_cancel_callback(midi->midi_in);
    midi->callback_set = false;
    rtmidi_close_port(midi->midi_in);
    //
    // Configure a new callback.
    //
    rtmidi_open_port(midi->midi_in, requested_port, "Arctracker Main Input");
    rtmidi_in_set_callback(midi->midi_in, handle_message, midi);
    midi->callback_set = true;
    return true;
}

static void handle_message(const double timestamp, const unsigned char *message, const size_t message_size, void *user_data)
{
    #ifdef DEBUG_MIDI
    if (message_size > 0)
    {
        for (size_t i = 0; i < message_size; i++) printf("%02X ", (unsigned int) message[i]);
        printf("\n");
    }
    #endif
    if (message_size < 3) return;
    (void) timestamp;
    const midi_subsystem_t *midi = (midi_subsystem_t *) user_data;
    const unsigned char status = message[0] & 0xf0;
    const unsigned char note = message[1];
    const unsigned char velocity = message[2];
    if (status == MIDI_CHAN_1_NOTE_ON && velocity > 0)
    {
        const midi_command_t command = (midi_command_t) {
            .cmd_type = NOTE_ON,
            .data = (midi_command_data_t) {
                .note_on = (midi_note_on_command_t) {
                    .track = atomic_load(&midi->note_input.selected_channel),
                    .instrument_no = atomic_load(&midi->note_input.selected_instrument),
                    .note = note - 48,
                    .velocity = velocity,
                    .is_keyboard = false,
                }
            }
        };
        midi_queue_add(midi->midi_queue, command);
    }
    else if (status == MIDI_CHAN_1_NOTE_OFF || (status == MIDI_CHAN_1_NOTE_ON && velocity == 0))
    {
        const midi_command_t command = (midi_command_t) {
            .cmd_type = NOTE_OFF,
            .data = (midi_command_data_t) {
                .note_off = (midi_note_off_command_t) {
                    .track = atomic_load(&midi->note_input.selected_channel),
                }
            }
        };
        midi_queue_add(midi->midi_queue, command);
    }
}

void midi_set_playback_channel(midi_subsystem_t *midi, const int channel)
{
    atomic_store(&midi->note_input.selected_channel, channel);
}

void midi_set_playback_instrument(midi_subsystem_t *midi, const uint8_t instrument)
{
    atomic_store(&midi->note_input.selected_instrument, instrument);
}

void keyboard_note_on(const midi_subsystem_t *midi, const int note)
{
    const midi_command_t command = (midi_command_t) {
        .cmd_type = NOTE_ON,
        .data = (midi_command_data_t) {
            .note_on = (midi_note_on_command_t) {
                .track = atomic_load(&midi->note_input.selected_channel),
                .instrument_no = atomic_load(&midi->note_input.selected_instrument),
                .note = note,
                .is_keyboard = true,
            }
        }
    };
    midi_queue_add(midi->midi_queue, command);
}

void midi_destroy(midi_subsystem_t *midi)
{
    if (midi == NULL) return;
    if (midi->midi_in)
    {
        if (midi->callback_set) rtmidi_in_cancel_callback(midi->midi_in);
        rtmidi_close_port(midi->midi_in);
        rtmidi_in_free(midi->midi_in);
    }
    deallocate(MAIN, midi);
}
