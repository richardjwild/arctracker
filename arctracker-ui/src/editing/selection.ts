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

import { patternGrid, PatternGridPosition } from "./patternGrid.ts";
import { useStore } from "../store/useStore.ts";
import { patternEvents } from "./patternEvents.ts";

export type PatternSelection = {
  anchor: PatternGridPosition,
  focus: PatternGridPosition,
}

export type PatternSelectionBounds = {
  top: number,
  bottom: number,
  left: number,
  right: number,
}

export const selection = {
  navigateGrid: (move: () => PatternGridPosition, extendSelection: boolean) => {
    const before = patternGrid.currentPosition();
    const after = move();
    if (extendSelection && patternEvents.editing()) {
      const existing = useStore.getState().patternSelection;
      useStore.getState().setPatternSelection({
        anchor: existing?.anchor ?? before,
        focus: after,
      });
    } else {
      selection.clearPatternSelection();
    }
  },

  patternSelectionBounds: (): PatternSelectionBounds | null => {
    const selection = useStore.getState().patternSelection;
    if (!selection) return null;
    return {
      top: Math.min(
        selection.anchor.patternIndex,
        selection.focus.patternIndex,
      ),
      bottom: Math.max(
        selection.anchor.patternIndex,
        selection.focus.patternIndex,
      ),
      left: Math.min(selection.anchor.track, selection.focus.track),
      right: Math.max(selection.anchor.track, selection.focus.track),
    };
  },

  clearPatternSelection: () => {
    useStore.getState().setPatternSelection(null);
  },

  movePatternSelection: (rows: number) => {
    const selection = useStore.getState().patternSelection;
    if (!selection) return null;
    const currentPattern = useStore.getState().currentPattern;
    const bottomRow = currentPattern.lines.length - 1;
    const newAnchor: PatternGridPosition = {
      track: selection.anchor.track,
      patternIndex: Math.max(Math.min(selection.anchor.patternIndex + rows, bottomRow), 0),
    };
    const newFocus: PatternGridPosition = {
      track: selection.focus.track,
      patternIndex: Math.max(Math.min(selection.focus.patternIndex + rows, bottomRow), 0),
    }
    useStore.getState().setPatternSelection({
      anchor: newAnchor,
      focus: newFocus
    });
  },
};
