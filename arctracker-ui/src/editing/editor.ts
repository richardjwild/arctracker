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

import { useStore } from "../store/useStore.ts";
import { Cursor, CursorPosition } from "./cursor.ts";
import { alerting } from "../alerting/alert.ts";
import { transport } from "../transport/transport.ts";
import { engine } from "../engine/engine.ts";
import { userMessages } from "../messages/userMessages.ts";
import { messageFn } from "../language/messages.ts";

export type EditMode =
  | "none"
  | "patternEvents"
  | "instrument"
  | "patternLength"
  | "moduleMetaData"
  | "trackCount"
  | "tempo"
  | "setMultipleEffects"
  | "appConfig"
  | "goToPosition";

export type EditorState = {
  editMode: EditMode;
  cursorPosition: CursorPosition;
  sequencePosition: number;
};

export type EditHistoryState = {
  canUndo: boolean;
  canRedo: boolean;
};

export type EditCommand = {
  apply: (redoing: boolean) => Promise<boolean>;
  undo: () => Promise<void>;
  undoMessage: string;
};

type HistoryEntry = {
  command: EditCommand;
  beforeRevision: number;
  afterRevision: number;
};

function publishEditHistoryState() {
  useStore.getState().setEditHistoryState({
    canUndo: undoStack.length > 0,
    canRedo: redoStack.length > 0,
  });
}

const undoStack: HistoryEntry[] = [];
const redoStack: HistoryEntry[] = [];
const editModeStack: EditMode[] = [];
let nextRevisionId = 1;
let currentRevisionId = 0;
let savedRevisionId = 0;

export const editor = {
  setEditMode: (editMode: EditMode) => {
    const currentMode = useStore.getState().editorState.editMode;
    if (currentMode !== "none") editModeStack.push(currentMode);
    if (editMode === "none") editModeStack.length = 0;
    const editorState = useStore.getState().editorState;
    useStore.getState().setEditorState({
      ...editorState,
      editMode,
    });
  },

  restorePreviousEditMode: () => {
    const previousMode = editModeStack.pop() || "none";
    const editorState = useStore.getState().editorState;
    useStore.getState().setEditorState({
      ...editorState,
      editMode: previousMode,
    });
  },

  hasUnsavedChanges: (): boolean => currentRevisionId !== savedRevisionId,

  allChangesSaved: () => {
    savedRevisionId = currentRevisionId;
  },

  togglePatternEdit: () => {
    if (transport.playing()) return;
    const { editorState, setEditorState, setPatternSelection } =
      useStore.getState();
    setEditorState({
      ...editorState,
      editMode: editorState.editMode === "patternEvents" ? "none" : "patternEvents",
    });
    setPatternSelection(null);
  },

  cancelPatternEdit: () => {
    const { editorState, setEditorState } = useStore.getState();
    setEditorState({
      ...editorState,
      editMode: "none",
    });
  },

  increaseEffectsDisplayed: () => {
    const { editorState, effectsDisplayed } = useStore.getState();
    const track = editorState.cursorPosition.track;
    const newEffectsDisplayed = [...effectsDisplayed];
    if (newEffectsDisplayed[track] === 4) return;
    newEffectsDisplayed[track] += 1;
    engine.setEffectsDisplayed(track, newEffectsDisplayed[track]);
  },

  decreaseEffectsDisplayed: () => {
    const { editorState, effectsDisplayed, setEditorState } = useStore.getState();
    const track = editorState.cursorPosition.track;
    let cursor = new Cursor();
    let newEffectsDisplayed = [...effectsDisplayed];
    if (newEffectsDisplayed[track] === 0) return;
    newEffectsDisplayed[track] -= 1;
    cursor.effectsDisplayedDecreased();
    setEditorState({
      ...editorState,
      cursorPosition: cursor.currentPosition(),
    });
    engine.setEffectsDisplayed(track, newEffectsDisplayed[track]);
  },

  applyEdit: async (command: EditCommand) => {
    try {
      const revised = await command.apply(false);
      if (revised) {
        const entry: HistoryEntry = {
          command,
          beforeRevision: currentRevisionId,
          afterRevision: nextRevisionId,
        };
        nextRevisionId += 1;
        currentRevisionId = entry.afterRevision;
        undoStack.push(entry);
        redoStack.length = 0;
        publishEditHistoryState();
      }
    } catch (err) {
      void alerting.showError(err as string);
      throw err;
    }
  },

  undoEdit: async () => {
    const entry = undoStack.pop();
    if (!entry) return;
    try {
      await entry.command.undo();
      const message = entry.command.undoMessage;
      currentRevisionId = entry.beforeRevision;
      redoStack.push(entry);
      publishEditHistoryState();
      userMessages.logMessage({ type: "info", message: messageFn("undid")(message) })
    } catch (err) {
      undoStack.push(entry);
      void alerting.showError(err as string);
      throw err;
    }
  },

  redoEdit: async () => {
    const entry = redoStack.pop();
    if (!entry) return;
    try {
      await entry.command.apply(true);
      const message = entry.command.undoMessage;
      currentRevisionId = entry.afterRevision;
      undoStack.push(entry);
      publishEditHistoryState();
      userMessages.logMessage({ type: "info", message: messageFn("redid")(message) })
    } catch (err) {
      redoStack.push(entry);
      void alerting.showError(err as string);
      throw err;
    }
  },

  newModuleLoaded: () => {
    undoStack.length = 0;
    redoStack.length = 0;
    publishEditHistoryState();
    nextRevisionId = 1;
    currentRevisionId = 0;
    savedRevisionId = 0;
  },
};
