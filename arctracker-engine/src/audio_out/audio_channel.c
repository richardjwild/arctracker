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

#include "audio_channel.h"

void audio_channel_silence(audio_channel_t *channel)
{
    channel->audio_generator = null_audio_generator();
}

uint8_t audio_channel_get_stereo(audio_channel_t *channel)
{
    return channel->audio_spatialiser.get_amount(&channel->audio_spatialiser.state);
}
