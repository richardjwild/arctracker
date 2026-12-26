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

import { editor } from "./editor.ts";
import { useStore } from "../store/useStore.ts";
import { engine } from "../engine/engine.ts";
import { messageFn2 } from "../language/messages.ts";

export type ModuleTempo = { linesPerBeat: number; beatsPerMinute: number };

export const MaxLinesPerBeat = 256;
export const MinBeatsPerMinute = 33;
export const MaxBeatsPerMinute = 255;

export const tempo = {
  editing: () => useStore.getState().editorState.editMode === "tempo",

  showDialog: () => {
    editor.setEditMode("tempo");
  },

  hideDialog: () => {
    editor.restorePreviousEditMode();
  },

  setTempo: async () => {
    const { linesPerBeat, beatsPerMinute } = useStore.getState().draftTempo;
    const newLinesPerBeat = linesPerBeat;
    const newBeatsPerMinute = (newLinesPerBeat === 0) ? 0 : beatsPerMinute;
    const oldLinesPerBeat = useStore.getState().module.linesPerBeat;
    const oldBeatsPerMinute = useStore.getState().module.beatsPerMinute;
    void editor.applyEdit({
      apply: async () => {
        await engine.setTempo(newLinesPerBeat, newBeatsPerMinute);
        useStore.getState().updateTempo(newLinesPerBeat, newBeatsPerMinute);
        return true;
      },
      undo: async () => {
        await engine.setTempo(oldLinesPerBeat, oldBeatsPerMinute);
        useStore.getState().updateTempo(oldLinesPerBeat, oldBeatsPerMinute);
      },
      undoMessage: messageFn2("setTempo")(newLinesPerBeat.toString(), newBeatsPerMinute.toString())
    });
    tempo.hideDialog();
  },
};