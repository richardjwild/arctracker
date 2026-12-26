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

#include "sample_player.h"
#include <assert.h>
#include <math.h>
#include <string.h>
#include "memory/heap.h"
#include "player/period.h"
#include <stdio.h>
#ifdef DEBUG_SAMPLER
#include <stdio.h>
#endif

static void ensure_loop_fits(sampler_state_t *);
static bool generate_audio(audio_generator_state_t *, float *, unsigned int);
static float period_modulation(sampler_state_t *);
static void get_interpolation_pair(const float *, int, int, bool, int, float *, float *);
static float interpolate(interpolation_type_t, float, float, float);
static void pitch_slide_on(audio_generator_state_t *state, int, bool);
static void pitch_slide_off(audio_generator_state_t *state);
static void set_tone_portamento_target(audio_generator_state_t *, int);
static void tone_portamento_on(audio_generator_state_t *, int);
static void tone_portamento_off(audio_generator_state_t *);
static void vibrato_on(audio_generator_state_t *, int, int, pt_waveform_t, bool);
static void vibrato_off(audio_generator_state_t *);
static void arpeggio_on(audio_generator_state_t *, int, int, int, int);
static void arpeggio_off(audio_generator_state_t *);
static void set_glissando(audio_generator_state_t *, bool);
static void silence_after_delay(audio_generator_state_t *, int);
static void retrigger(audio_generator_state_t *, int);
static void advance_phase(audio_generator_state_t *, int);
static void clear_repeat(audio_generator_state_t *, int);
static void cancel_clear_repeat(audio_generator_state_t *);
static void tick(audio_generator_state_t *, int, int);
static void apply_pitch_slide(sampler_state_t *);
static void apply_tone_portamento(sampler_state_t *);
static void apply_vibrato(sampler_state_t *);
static void apply_arpeggio(sampler_state_t *, int);
static void apply_silence_after_delay(sampler_state_t *, int);
static void apply_retrigger(sampler_state_t *, int);
static void apply_clear_repeat(sampler_state_t *, int);

audio_generator_t sampler_init(
    const int note,
    const player_sample_t *sample,
    const player_sample_slice_t slice,
    const playback_policy_t *playback_policy,
    sampler_state_t *sampler_state)
{
    if (note_out_of_range(note))
    {
        return null_audio_generator();
    }
    const float period = period_for_note(note, sample->fine_tuning);
    memset(sampler_state, 0, sizeof(sampler_state_t));
    sampler_state->sample_data = sample->sample_data;
    sampler_state->phase_increment_per_period = sample->phase_increment_per_period;
    sampler_state->fine_tuning = sample->fine_tuning;
    sampler_state->sample_repeats = sample->sample_repeats;
    sampler_state->repeat_length = sample->repeat_length;
    sampler_state->repeat_end = sample->repeat_start + sample->repeat_length;
    sampler_state->sample_end = sample->sample_length;
    sampler_state->arpeggio.enabled = false;
    sampler_state->period = period;
    sampler_state->tone_portamento_on = false;
    sampler_state->tone_portamento_target_period = period;
    sampler_state->pitch_slide_on = false;
    sampler_state->pitch_slide_rate = 0;
    sampler_state->pitch_slide_factor = 1.0f;
    sampler_state->interpolation_type = playback_policy->interpolation_type;
    sampler_state->relative_pitch_bend = playback_policy->relative_pitch_bend;
    sampler_state->muted = false;
    sampler_state->vibrato_period_modulation = 0.0f;
    sampler_state->arpeggio_period_modulation = 0.0f;
    sampler_state->glissando_period_modulation = 0.0f;
    sampler_state->vibrato = (lfo_effect_t) {0};
    sampler_state->repeat_cleared = false;
    sampler_state->clear_repeat_delay = 0;
    if (sampler_state->sample_repeats)
    {
        ensure_loop_fits(sampler_state);
    }
    if (slice.length > 0 && slice.offset < (uint32_t) sample->sample_length)
    {
        sampler_state->phase_accumulator = (float) slice.offset;
        if (slice.offset < (uint32_t) sample->sample_length - slice.length)
            sampler_state->sample_end = (int) (slice.offset + slice.length);
    }
    const audio_generator_state_t generator_state = {
        .sampler = sampler_state,
    };
    return (audio_generator_t) {
        .state = generator_state,
        .generate_audio = generate_audio,
        .pitch_slide_on = pitch_slide_on,
        .pitch_slide_off = pitch_slide_off,
        .set_tone_portamento_target = set_tone_portamento_target,
        .tone_portamento_on = tone_portamento_on,
        .tone_portamento_off = tone_portamento_off,
        .vibrato_on = vibrato_on,
        .vibrato_off = vibrato_off,
        .arpeggio_on = arpeggio_on,
        .arpeggio_off = arpeggio_off,
        .set_glissando = set_glissando,
        .silence_after_delay = silence_after_delay,
        .retrigger = retrigger,
        .advance_phase = advance_phase,
        .clear_repeat = clear_repeat,
        .cancel_clear_repeat = cancel_clear_repeat,
        .tick = tick,
    };
}

static void ensure_loop_fits(sampler_state_t *sampler_state)
{
    if (sampler_state->repeat_length <= 0)
    {
        sampler_state->sample_repeats = false;
        return;
    }
    if (sampler_state->repeat_end > sampler_state->sample_end)
    {
        const int overshoot = sampler_state->repeat_end - sampler_state->sample_end;
        if (overshoot >= sampler_state->repeat_length)
        {
            sampler_state->sample_repeats = false;
            return;
        }
        sampler_state->repeat_end -= overshoot;
        sampler_state->repeat_length -= overshoot;
    }
    if (sampler_state->repeat_length > sampler_state->repeat_end)
    {
        const int overshoot = sampler_state->repeat_length - sampler_state->repeat_end;
        if (overshoot >= sampler_state->repeat_length)
        {
            sampler_state->sample_repeats = false;
            return;
        }
        sampler_state->repeat_length -= overshoot;
    }
}

static bool generate_audio(audio_generator_state_t *state, float *channel_buffer, unsigned int frames_to_write)
{
    sampler_state_t *sampler = state->sampler;
    const float period = sampler->period + period_modulation(sampler);
    const interpolation_type_t interpolation_type = sampler->interpolation_type;
    const float *sample_data = sampler->sample_data;
    const float phase_increment = sampler->phase_increment_per_period / (float) period;
    const bool sample_repeats = sampler->sample_repeats && !sampler->repeat_cleared;
    const float repeat_length = (float) sampler->repeat_length;
    const float playback_end = sample_repeats ? (float) sampler->repeat_end : (float) sampler->sample_end;
    float phase_accumulator = sampler->phase_accumulator;
    if (!isfinite(phase_increment) || phase_accumulator >= playback_end)
    {
        memset(channel_buffer, 0, frames_to_write * sizeof(float));
        return false;
    }
    int offset = 0;
    while (!sampler->muted && frames_to_write > 0)
    {
        const int phase = (int) floorf(phase_accumulator);
        float s1, s2;
        get_interpolation_pair(sample_data, phase, (int) playback_end, sample_repeats, (int) repeat_length, &s1, &s2);
        channel_buffer[offset++] = interpolate(interpolation_type, s1, s2, phase_accumulator - (float) phase);
        frames_to_write--;
        phase_accumulator += phase_increment;
        if (phase_accumulator >= playback_end)
        {
            if (!sample_repeats || repeat_length <= 1) break;
            while (phase_accumulator >= playback_end) phase_accumulator -= repeat_length;
        }
    }
    if (frames_to_write > 0)
    {
        // The sample ended before we wrote all the requested frames, or it is muted.
        memset(channel_buffer + offset, 0, frames_to_write * sizeof(float));
        return false;
    }
    sampler->phase_accumulator = phase_accumulator;
    return !sampler->muted && phase_accumulator < playback_end;;
}

static float period_modulation(sampler_state_t *sampler)
{
    return sampler->vibrato_period_modulation + sampler->arpeggio_period_modulation + sampler->glissando_period_modulation;
}

static void get_interpolation_pair(
    const float *sample_data,
    const int phase,
    const int playback_end,
    const bool sample_repeats,
    const int repeat_length,
    float *s1,
    float *s2
) {
    assert(phase >= 0);
    assert(phase < playback_end);
    *s1 = sample_data[phase];
    if (phase < playback_end - 1)
    {
        *s2 = sample_data[phase + 1];
    }
    else if (sample_repeats)
    {
        assert(phase >= repeat_length - 1);
        *s2 = sample_data[phase + 1 - repeat_length];
    }
    else
    {
        *s2 = *s1;
    }
}

static float interpolate(const interpolation_type_t type, const float s1, const float s2, const float fraction)
{
    return type == INTERPOLATE_LINEAR
        ? s1 + (s2 - s1) * fraction
        : s1;
}

static void pitch_slide_on(audio_generator_state_t *state, const int slide_rate, const bool fine)
{
    sampler_state_t *sampler = state->sampler;
    sampler->pitch_slide_rate = slide_rate;
    if (sampler->relative_pitch_bend)
    {
        // Relative pitch bend runs at a rate of (slide_rate / 32) semitones per tick. Hence 384 = 32 * 12.
        sampler->pitch_slide_factor = powf(2.0f, (float) slide_rate / 384.0f);
    }
    sampler->pitch_slide_fine = fine;
    if (sampler->pitch_slide_fine)
    {
        apply_pitch_slide(sampler);
    }
    sampler->pitch_slide_on = true;
}

static void pitch_slide_off(audio_generator_state_t *state)
{
    sampler_state_t *sampler = state->sampler;
    sampler->pitch_slide_rate = 0;
    sampler->pitch_slide_on = false;
}

static void set_tone_portamento_target(audio_generator_state_t *state, const int target_note)
{
    sampler_state_t *sampler = state->sampler;
    sampler->tone_portamento_target_period = period_for_note(target_note, sampler->fine_tuning);
}

static void tone_portamento_on(audio_generator_state_t *state, const int slide_rate)
{
    sampler_state_t *sampler = state->sampler;
    sampler->tone_portamento_on = true;
    if (sampler->relative_pitch_bend)
    {
        // Relative pitch bend runs at a rate of (slide_rate / 32) semitones per tick. Hence 384 = 32 * 12.
        if (sampler->tone_portamento_target_period > sampler->period)
            sampler->pitch_slide_factor = powf(2.0f, (float) slide_rate / 384.0f);
        else
            sampler->pitch_slide_factor = powf(2.0f, (float) -slide_rate / 384.0f);
    }
    else
    {
        if (sampler->tone_portamento_target_period > sampler->period)
            sampler->pitch_slide_rate = slide_rate;
        else
            sampler->pitch_slide_rate = -slide_rate;
    }
}

static void tone_portamento_off(audio_generator_state_t *state)
{
    sampler_state_t *sampler = state->sampler;
    sampler->tone_portamento_on = false;
}

static void vibrato_on(audio_generator_state_t *state, const int rate, const int depth, const pt_waveform_t waveform, const bool retrigger)
{
    sampler_state_t *sampler = state->sampler;
    sampler->vibrato.rate = (uint8_t) rate;
    sampler->vibrato.depth = (uint8_t) depth;
    sampler->vibrato.waveform = waveform;
    if (retrigger && !sampler->vibrato.enabled)
    {
        sampler->vibrato.phase = 0;
    }
    sampler->vibrato.enabled = true;
}

static void vibrato_off(audio_generator_state_t *state)
{
    sampler_state_t *sampler = state->sampler;
    sampler->vibrato.enabled = false;
    sampler->vibrato_period_modulation = 0;
}

static void arpeggio_on(audio_generator_state_t *state, const int bottom_note, const int interval_1, const int interval_2, const int speed)
{
    sampler_state_t *sampler = state->sampler;
    if (sampler->arpeggio.enabled
        && sampler->arpeggio.bottom_note == bottom_note
        && sampler->arpeggio.interval_1 == interval_1
        && sampler->arpeggio.interval_2 == interval_2)
    {
        // The arpeggio was already on with the same parameters, no need to change anything except possibly the speed.
        sampler->arpeggio.speed = speed;
        return;
    }
    sampler->arpeggio.enabled = true;
    sampler->arpeggio.bottom_note = bottom_note;
    sampler->arpeggio.interval_1 = interval_1;
    sampler->arpeggio.interval_2 = interval_2;
    sampler->arpeggio.speed = speed;
    uint16_t middle_note = (uint16_t) (bottom_note + interval_1);
    uint16_t top_note = (uint16_t) (bottom_note + interval_2);
    if (note_out_of_range(middle_note)) middle_note =(uint16_t) bottom_note;
    if (note_out_of_range(top_note)) top_note = (uint16_t) bottom_note;
    const double fine_tuning = sampler->fine_tuning;
    sampler->arpeggio.chord[0] = period_for_note(bottom_note, fine_tuning) - sampler->period;
    sampler->arpeggio.chord[1] = period_for_note(middle_note, fine_tuning) - sampler->period;
    sampler->arpeggio.chord[2] = period_for_note(top_note, fine_tuning) - sampler->period;
}

static void arpeggio_off(audio_generator_state_t *state)
{
    sampler_state_t *sampler = state->sampler;
    sampler->arpeggio.enabled = false;
    sampler->arpeggio_period_modulation = 0;
}

static void set_glissando(audio_generator_state_t *state, const bool glissando_on)
{
    sampler_state_t *sampler = state->sampler;
    sampler->glissando_on = glissando_on;
}

static void silence_after_delay(audio_generator_state_t *state, const int silence_delay)
{
    sampler_state_t *sampler = state->sampler;
    sampler->silence_delay = silence_delay;
}

static void retrigger(audio_generator_state_t *state, const int retrigger_delay)
{
    sampler_state_t *sampler = state->sampler;
    sampler->retrigger_delay = retrigger_delay;
}

static void advance_phase(audio_generator_state_t *state, const int frames)
{
    sampler_state_t *sampler = state->sampler;
    if ((int) sampler->phase_accumulator + frames < sampler->sample_end)
    {
        sampler->phase_accumulator += (float) frames;
    }
    else if (sampler->sample_repeats)
    {
        sampler->phase_accumulator += (float) frames;
        while ((int) sampler->phase_accumulator >= sampler->sample_end)
            sampler->phase_accumulator -= (float) sampler->repeat_length;
    }
}

static void clear_repeat(audio_generator_state_t *state, const int ticks)
{
    sampler_state_t *sampler = state->sampler;
    if (ticks == 0)
        sampler->repeat_cleared = true;
    else
        sampler->clear_repeat_delay = ticks;
}

static void cancel_clear_repeat(audio_generator_state_t *state)
{
    sampler_state_t *sampler = state->sampler;
    sampler->clear_repeat_delay = 0;
}

#ifdef DEBUG_SAMPLER
static void print_state(const sampler_state_t *sampler, const int tick, const int ticks_per_event)
{
    printf("(%02d/%02d) %s %s %s %s %s %s\n",
        tick,
        ticks_per_event,
        sampler->volume_slide_rate != 0 ? "[VOL]" : " VOL ",
        sampler->pitch_slide_rate != 0 ? "[PIT]" : " PIT ",
        sampler->tone_portamento_on ? "[POR]" : " POR ",
        sampler->vibrato.enabled ? "[VIB]" : " VIB ",
        sampler->tremolo.enabled ? "[TRE]" : " TRE ",
        sampler->arpeggio.enabled ? "[ARP]" : " ARP ");
}
#endif

static void tick(audio_generator_state_t *state, const int tick, const int ticks_per_event)
{
    (void) ticks_per_event;
    if (tick == 0) return;
    sampler_state_t *sampler = state->sampler;
    #ifdef DEBUG_SAMPLER
    print_state(sampler, tick, ticks_per_event);
    #endif
    if (sampler->pitch_slide_on && !sampler->pitch_slide_fine)
        apply_pitch_slide(sampler);
    if (sampler->tone_portamento_on)
        apply_tone_portamento(sampler);
    if (sampler->vibrato.enabled)
        apply_vibrato(sampler);
    if (sampler->arpeggio.enabled)
        apply_arpeggio(sampler, tick);
    if (sampler->silence_delay != 0)
        apply_silence_after_delay(sampler, tick);
    if (sampler->retrigger_delay != 0)
        apply_retrigger(sampler, tick);
    if (sampler->clear_repeat_delay != 0)
        apply_clear_repeat(sampler, tick);
}

static void apply_pitch_slide(sampler_state_t *sampler)
{
    float new_period = sampler->period;
    if (sampler->relative_pitch_bend)
    {
        new_period *= sampler->pitch_slide_factor;
    }
    else
    {
        new_period += (float) sampler->pitch_slide_rate;
    }
    if (new_period < PERIOD_MIN) new_period = PERIOD_MIN;
    if (new_period > PERIOD_MAX) new_period = PERIOD_MAX;
    sampler->period = new_period;
}

static void apply_tone_portamento(sampler_state_t *sampler)
{
    //
    // sampler->pitch_slide_rate and sampler->pitch_slide_factor are already set for the required slide direction.
    //
    const float target_period = sampler->tone_portamento_target_period;
    const bool period_increasing = sampler->period < target_period;
    float new_period = sampler->period;
    if (sampler->relative_pitch_bend)
    {
        new_period *= sampler->pitch_slide_factor;
    }
    else
    {
        new_period += (float) sampler->pitch_slide_rate;
    }
    if (period_increasing && new_period > target_period)
    {
        new_period = target_period;
        sampler->tone_portamento_on = false;
    }
    if (!period_increasing && new_period < target_period)
    {
        new_period = target_period;
        sampler->tone_portamento_on = false;
    }
    if (sampler->glissando_on)
    {
        const float snapped_period = nearest_note_period(new_period, sampler->fine_tuning);
        sampler->glissando_period_modulation = snapped_period - new_period;
    }
    else
    {
        sampler->glissando_period_modulation = 0;
    }
    sampler->period = new_period;
}

static void apply_vibrato(sampler_state_t *sampler)
{
    const uint8_t rate = sampler->vibrato.rate;
    const uint8_t depth = sampler->vibrato.depth;
    const float lfo_value = lfo_pt_waveform(sampler->vibrato.waveform, sampler->vibrato.phase);
    const float period_modulation = lfo_value * (float) depth * 2.0f;
    sampler->vibrato_period_modulation = period_modulation;
    sampler->vibrato.phase = (sampler->vibrato.phase + rate) % PT_LFO_WAVELENGTH;
}

static void apply_arpeggio(sampler_state_t *sampler, const int tick)
{
    if (tick % sampler->arpeggio.speed != 0) return;
    sampler->arpeggio_period_modulation = sampler->arpeggio.chord[sampler->arpeggio.counter % 3];
    sampler->arpeggio.counter += 1;
}

static void apply_silence_after_delay(sampler_state_t *sampler, const int tick)
{
    if (tick == sampler->silence_delay)
        sampler->muted = true;
}

static void apply_retrigger(sampler_state_t *sampler, const int tick)
{
    if (tick % sampler->retrigger_delay == 0)
        sampler->phase_accumulator = 0.0f;
}

static void apply_clear_repeat(sampler_state_t *sampler, const int tick)
{
    if (tick == sampler->clear_repeat_delay)
    {
        sampler->repeat_cleared = true;
        sampler->clear_repeat_delay = 0;
    }
}
