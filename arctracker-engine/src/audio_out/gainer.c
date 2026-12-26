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

#include "gainer.h"
#include <assert.h>
#include <math.h>
#include "player/module.h"

static int modulate_volume(const gainer_state_t *);
static const float *get_curve(gainer_state_t *state);
static void apply_volume_slide(gainer_state_t *state);
static void apply_tremolo(gainer_state_t *state);
static void calculate_gain_for_tick(gainer_state_t *, int, unsigned long);

void gainer_init_curves(gain_curves_t *gain_curves)
{
    const float volume_max = (float) INTERNAL_VOLUME_MAX;
    for (int vol = 0; vol <= INTERNAL_VOLUME_MAX; vol++)
    {
        gain_curves->linear[vol] = (float) vol / volume_max;
        const float exponent = (float) vol / volume_max;
        gain_curves->exponential[vol] = (powf(volume_max + 1.0f, exponent) - 1.0f) / volume_max;
    }
    gain_curves->initialised = true;
}

gainer_state_t gainer_init(const gain_curves_t *gain_curves, const volume_mapping_type_t volume_mapping)
{
    assert(gain_curves->initialised);
    const gainer_state_t state = {
        .volume = INTERNAL_VOLUME_MAX,
        .gain = 1.0f,
        .frame_gain_delta = 0.0f,
        .modulation = 0,
        .slide_rate = 0,
        .slide_fine = false,
        .volume_mapping = volume_mapping,
        .gain_curves = gain_curves,
        .tremolo = (lfo_effect_t) {
            .enabled = false,
        }
    };
    return state;
}

void gainer_apply(gainer_state_t *state, float *channel_buffer, const unsigned int frames_requested)
{
    double gain = state->gain;
    const double gain_delta = state->frame_gain_delta;
    assert(gain >= 0.0);
    assert(gain <= 1.0);
    for (unsigned int frame = 0; frame < frames_requested; frame++)
    {
        channel_buffer[frame] *= (float) gain;
        gain += gain_delta;
        if (gain > 1.0f) gain = 1.0f;
        if (gain < 0.0f) gain = 0.0f;
    }
    state->gain = gain;
}

void gainer_tick(gainer_state_t *state, const int ticks, const unsigned long tick_duration_frames)
{
    const int volume_start = modulate_volume(state);
    if (ticks == 0 && state->slide_fine)
        apply_volume_slide(state);
    if (ticks != 0 && !state->slide_fine)
        apply_volume_slide(state);
    if (ticks != 0 || !state->tremolo.enabled)
        apply_tremolo(state);
    calculate_gain_for_tick(state, volume_start, tick_duration_frames);
}

void gainer_set_volume(gainer_state_t *state, const int volume)
{
    state->volume = volume;
}

void gainer_volume_slide_on(gainer_state_t *state, const int slide_rate, const bool fine)
{
    state->slide_rate = slide_rate;
    state->slide_fine = fine;
}

void gainer_volume_slide_off(gainer_state_t *state)
{
    state->slide_rate = 0;
    state->slide_fine = false;
}

void gainer_tremolo_on(gainer_state_t *state, const int rate, const int depth, const pt_waveform_t waveform, const bool retrigger)
{
    state->tremolo.rate = (uint8_t) rate;
    state->tremolo.depth = (uint8_t) depth;
    state->tremolo.waveform = waveform;
    if (retrigger && !state->tremolo.enabled)
    {
        state->tremolo.phase = 0;
    }
    state->tremolo.enabled = true;
}

void gainer_tremolo_off(gainer_state_t *state)
{
    state->tremolo.enabled = false;
}

/*
 * This function is called only when a note-on event is triggered by the user manually. In this situation, it is
 * possible that playback may be paused, in which case the player will not be calling gainer_tick. This means that
 * calculate_gain_for_tick will not be called either, so we must set the gain here instead. We also disable the
 * modulations because they should not be applied to a note-on that was triggered manually.
 */
void gainer_midi_note_on(gainer_state_t *state, const int volume)
{
    gainer_set_volume(state, volume);
    gainer_volume_slide_off(state);
    gainer_tremolo_off(state);
    state->modulation = 0;
    const float *curve = get_curve(state);
    state->gain = curve[volume];
    state->frame_gain_delta = 0.0;
}

void gainer_set_volume_mapping(gainer_state_t *state, const volume_mapping_type_t volume_mapping_type)
{
    state->volume_mapping = volume_mapping_type;
}

static int modulate_volume(const gainer_state_t *state)
{
    const int volume = state->volume + state->modulation;
    if (volume < 0) return 0;
    if (volume > INTERNAL_VOLUME_MAX) return INTERNAL_VOLUME_MAX;
    return volume;
}

static const float *get_curve(gainer_state_t *state)
{
    return state->volume_mapping == VOLUME_ARCHIMEDES
        ? state->gain_curves->exponential
        : state->gain_curves->linear;
}

static void apply_volume_slide(gainer_state_t *state)
{
    if (state->slide_rate == 0)
    {
        return;
    }
    int new_volume = state->volume + state->slide_rate;
    if (new_volume < 0) new_volume = 0;
    if (new_volume > INTERNAL_VOLUME_MAX) new_volume = INTERNAL_VOLUME_MAX;
    state->volume = new_volume;
}

static void apply_tremolo(gainer_state_t *state)
{
    if (!state->tremolo.enabled)
    {
        state->modulation = 0;
        return;
    }
    const uint8_t rate = state->tremolo.rate;
    const uint8_t depth = state->tremolo.depth;
    const float lfo_value = lfo_pt_waveform(state->tremolo.waveform, state->tremolo.phase);
    const float modulation = lfo_value * (float) depth * 16.0f;
    state->modulation = (int) modulation;
    state->tremolo.phase = (state->tremolo.phase + rate) % PT_LFO_WAVELENGTH;
}

/*
 * Traditional trackers apply volume slides and tremolo by adjusting volume once per tick. That causes a discontinuity
 * in the audio signal, which is innocuous much of the time, but on a spectrally pure sound at higher slide rates it
 * produces audible zipper noise. (This is precisely the situation you will have if, for example, you are trying to
 * synthesize a kick drum sound by applying pitch and volume slides to a looped sine wave). To avoid this, we need to
 * modulate the volume much more smoothly. We therefore calculate the gain required at the beginning and the end of
 * each tick, then we calculate the amount (frame_gain_delta) to adjust the gain by each sample frame. The adjustment
 * is then applied in the gainer_apply function. If tremolo is off and no volume slide is happening, frame_gain_delta
 * will come out as zero.
 */
static void calculate_gain_for_tick(gainer_state_t *state, const int volume_start, const unsigned long frames)
{
    assert(frames > 0);
    const float *curve = get_curve(state);
    state->gain = curve[volume_start];
    const int volume_end = modulate_volume(state);
    const double tick_gain_delta = curve[volume_end] - state->gain;
    state->frame_gain_delta = tick_gain_delta / (float) frames;
}
