/*
 * This file is part of Arctracker.
 *
 * Arctracker is free software: you can redistribute it and/or modify it under
 * the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version.
 *
 * Arctracker is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along with
 * Arctracker. If not, see https://www.gnu.org/licenses/.
 */

import { engine } from "../engine/engine.ts";
import { SelectedSampleRate } from "../config/appConfig.ts";
import { userMessages } from "../messages/userMessages.ts";
import { message, messageFn2 } from "../language/messages.ts";

export type AudioDeviceInfo = {
  deviceIndex: number;
  name: string;
  hostApiName: string;
}

export type PlaybackState = {
  running: boolean;
  sampleRate: number;
  reportedLatency: number;
}

function printPlaybackState(playbackState: PlaybackState) {
  if (!playbackState.running) {
    userMessages.logMessage({
      type: "warning",
      message: message("playerNotRunning"),
    });
    return;
  }
  const sampleRate = playbackState.sampleRate.toString();
  const reportedLatency = (1000 * playbackState.reportedLatency).toFixed(2).toString();
  userMessages.logMessage({
    type: "info",
    message: messageFn2("outputDeviceOpened")(sampleRate, reportedLatency),
  });
}

export const audioDevice = {
  getAvailableOutputs: async (): Promise<AudioDeviceInfo[]> => {
    return await engine.getAvailableOutputs();
  },

  useDefaultOutputDevice: async (selectedSampleRate: SelectedSampleRate) => {
    const sampleRate = selectedSampleRate === "auto" ? null : selectedSampleRate;
    await engine.useDefaultOutput(sampleRate);
    engine.getPlaybackState().then(printPlaybackState);
  },

  useOutputDevice: async (device: AudioDeviceInfo, selectedSampleRate: SelectedSampleRate) => {
    const sampleRate = selectedSampleRate === "auto" ? null : selectedSampleRate;
    await engine.useOutput(device.deviceIndex, device.name, device.hostApiName, sampleRate);
    engine.getPlaybackState().then(printPlaybackState);
  },
};