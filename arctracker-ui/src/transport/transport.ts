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
import { useStore } from "../store/useStore.ts";
import { sequence } from "../editing/sequence.ts";
import { PatternLine } from "../editing/patternEvents.ts";

export type TransportState = {
  playbackAvailable: boolean;
  playing: boolean;
  looping: boolean;
  sequencePos: number;
  patternIndex: number;
};

export type CurrentPattern = {
  patternNo: number;
  lines: PatternLine[];
};

export const transport = {
  playbackAvailable: () => useStore.getState().transportState.playbackAvailable,

  playing: () => useStore.getState().transportState.playing,

  togglePlay: () => {
    if (!transport.playbackAvailable()) return;
    if (!transport.playing())
      transport.sequenceSeek(sequence.currentPosition());
    engine.togglePlay();
  },

  toggleLoop: () => {
    engine.toggleLoop();
  },

  sequenceSeek: (toSequencePos: number) => {
    const sequence = useStore.getState().sequence;
    if (toSequencePos >= 0 && toSequencePos < sequence.length)
      engine.seek(toSequencePos, 0);
  },

  sequenceSeekToStart: () => {
    transport.sequenceSeek(0);
  },

  sequenceSeekToEnd: () => {
    const { sequence } = useStore.getState();
    transport.sequenceSeek(sequence.length - 1);
  },

  sequenceSeekForwards: () => {
    const sequencePos = useStore.getState().transportState.sequencePos;
    transport.sequenceSeek(sequencePos + 1);
  },

  sequenceSeekBackwards: () => {
    const sequencePos = useStore.getState().transportState.sequencePos;
    transport.sequenceSeek(sequencePos - 1);
  },
};
