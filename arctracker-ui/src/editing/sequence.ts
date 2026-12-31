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
import { editor, EditCommand } from "./editor.ts";
import { transport } from "../transport/transport.ts";
import { cursor } from "./cursor.ts";
import { pattern } from "./pattern.ts";
import { engine } from "../engine/engine.ts";
import { messageFn, messageFn2 } from "../language/messages.ts";

function ensureSequencePosition() {
  const moduleSequence = useStore.getState().sequence;
  if (sequence.currentPosition() >= moduleSequence.length)
    sequence.updatePosition(moduleSequence.length - 1);
}

function basicEditCommand(before: number[], after: number[]): EditCommand {
  return {
    apply: async () => {
      await engine.setSequence(after);
      useStore.getState().setSequence(after);
      ensureSequencePosition();
      pattern.ensurePatternIndex();
      return true;
    },
    undo: async () => {
      await engine.setSequence(before);
      useStore.getState().setSequence(before);
      ensureSequencePosition();
      pattern.ensurePatternIndex();
    },
    undoMessage: "", // This will be overridden.
  };
}

async function setPattern(sequenceIndex: number, patternNo: number) {
  if (transport.playing()) return;
  const { sequence } = useStore.getState();
  if (sequenceIndex < 0 || sequenceIndex >= sequence.length) return;
  const { numPatterns } = useStore.getState().module;
  if (patternNo < 0 || patternNo >= numPatterns) return;
  const updatedSequence = [...sequence];
  updatedSequence[sequenceIndex] = patternNo;
  const command = {
    ...basicEditCommand(sequence, updatedSequence),
    undoMessage: messageFn2("setPatternAtPosition")(sequenceIndex.toString(), (patternNo + 1).toString()),
  };
  await editor.applyEdit(command);
}

export const sequence = {
  currentPosition: () => {
    return useStore.getState().editorState.sequencePosition;
  },

  goToStart: () => {
    sequence.updatePosition(0);
  },

  goToEnd: () => {
    const moduleSequence = useStore.getState().sequence;
    sequence.updatePosition(moduleSequence.length - 1);
  },

  advance: () => {
    sequence.updatePosition(sequence.currentPosition() + 1);
  },

  reverse: () => {
    sequence.updatePosition(sequence.currentPosition() - 1);
  },

  updatePosition: (sequencePosition: number) => {
    const { editorState, setEditorState } = useStore.getState();
    const { sequence } = useStore.getState();
    if (sequencePosition < 0 || sequencePosition >= sequence.length) return;
    const patternLengths = useStore.getState().module.patternLengths;
    const patternNo = sequence[sequencePosition];
    const patternLength = patternLengths[patternNo];
    let patternIndex = cursor.currentPosition().patternIndex;
    if (!patternLength) patternIndex = 0;
    else if (patternIndex >= patternLength) patternIndex = patternLength - 1;
    setEditorState({
      ...editorState,
      sequencePosition,
      cursorPosition: {
        ...editorState.cursorPosition,
        patternIndex,
      },
    });
    if (!transport.playing()) transport.sequenceSeek(sequencePosition);
  },

  incrementPatternAtCurrentPosition: () => {
    const { sequencePosition } = useStore.getState().editorState;
    const moduleSequence = useStore.getState().sequence;
    const pattern = moduleSequence[sequencePosition];
    void setPattern(sequencePosition, pattern + 1);
  },

  decrementPatternAtCurrentPosition: () => {
    const { sequencePosition } = useStore.getState().editorState;
    const moduleSequence = useStore.getState().sequence;
    const pattern = moduleSequence[sequencePosition];
    void setPattern(sequencePosition, pattern - 1);
  },

  createPatternAtCurrentPosition: async () => {
    if (transport.playing()) return;
    const originalSequence = useStore.getState().sequence;
    const sequencePosition = sequence.currentPosition();
    const command: EditCommand = {
      apply: async () => {
        const newPatternNo = await pattern.createPattern();
        const updatedSequence = [...originalSequence];
        updatedSequence[sequencePosition] = newPatternNo;
        useStore.getState().setSequence(updatedSequence);
        await engine.setSequence(updatedSequence);
        return true;
      },
      undo: async () => {
        const createdPatternNo = useStore.getState().sequence[sequencePosition];
        useStore.getState().setSequence(originalSequence);
        await engine.setSequence(originalSequence);
        await pattern.deletePattern(createdPatternNo);
      },
      undoMessage: messageFn("createNewPatternAt")((sequencePosition + 1).toString())
    }
    await editor.applyEdit(command);
  },

  insertBefore: async (createNewPattern: boolean = false) => {
    if (transport.playing()) return;
    const sequencePosition = sequence.currentPosition();
    const command: EditCommand = {
      apply: async () => {
        const moduleSequence = useStore.getState().sequence;
        const patternNo = createNewPattern
          ? await pattern.createPattern()
          : moduleSequence[sequencePosition];
        const updatedSequence = [...moduleSequence];
        updatedSequence.splice(sequencePosition, 0, patternNo);
        useStore.getState().setSequence(updatedSequence);
        await engine.setSequence(updatedSequence);
        return true;
      },
      undo: async () => {
        const moduleSequence = useStore.getState().sequence;
        const updatedSequence = [...moduleSequence];
        updatedSequence.splice(sequencePosition, 1);
        await engine.setSequence(updatedSequence);
        useStore.getState().setSequence(updatedSequence);
        if (createNewPattern) {
          const createdPattern = moduleSequence[sequencePosition];
          await pattern.deletePattern(createdPattern);
        }
        ensureSequencePosition();
      },
      undoMessage: messageFn("insertSequenceBefore")((sequencePosition + 1).toString())
    }
    await editor.applyEdit(command);
  },

  insertAfter: async (createNewPattern: boolean = false) => {
    if (transport.playing()) return;
    const sequencePosition = sequence.currentPosition();
    const command: EditCommand = {
      apply: async () => {
        const moduleSequence = useStore.getState().sequence;
        const patternNo = createNewPattern
          ? await pattern.createPattern()
          : moduleSequence[sequencePosition];
        const updatedSequence = [...moduleSequence];
        updatedSequence.splice(sequencePosition + 1, 0, patternNo);
        useStore.getState().setSequence(updatedSequence);
        await engine.setSequence(updatedSequence);
        sequence.advance();
        return true;
      },
      undo: async () => {
        const moduleSequence = useStore.getState().sequence;
        const updatedSequence = [...moduleSequence];
        updatedSequence.splice(sequencePosition + 1, 1);
        await engine.setSequence(updatedSequence);
        useStore.getState().setSequence(updatedSequence);
        if (createNewPattern) {
          const createdPattern = moduleSequence[sequencePosition + 1];
          await pattern.deletePattern(createdPattern);
        }
        ensureSequencePosition();
      },
      undoMessage: messageFn("insertSequenceAfter")((sequencePosition + 1).toString()),
    }
    await editor.applyEdit(command);
  },

  delete: async () => {
    if (transport.playing()) return;
    const moduleSequence = useStore.getState().sequence;
    if (moduleSequence.length === 1) return;
    const sequencePosition = sequence.currentPosition();
    const updatedSequence = [...moduleSequence];
    updatedSequence.splice(sequencePosition, 1);
    const command = {
      ...basicEditCommand(moduleSequence, updatedSequence),
      undoMessage: messageFn("deleteSequencePosition")((sequencePosition + 1).toString()),
    };
    await editor.applyEdit(command);
  },
};
