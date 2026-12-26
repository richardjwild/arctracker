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
import { engine } from "../engine/engine.ts";
import { editor, EditCommand } from "./editor.ts";
import { cursor, Cursor, CursorField } from "./cursor.ts";
import { hexadecimal } from "../rendering/hexadecimal.ts";
import { patternGrid } from "./patternGrid.ts";
import { selection } from "./selection.ts";
import { sequence } from "./sequence.ts";
import { messageFn, messageFn2 } from "../language/messages.ts";

export type Effect = {
  effectCode: number[];
  effectData: number[];
}

export type PatternEvent = {
  note: number;
  sampleNo: number;
  effects: Effect[];
}

export type PatternLine = {
  row: number;
  events: PatternEvent[];
}

export type EventEdit = {
  patternNo: number;
  patternIndex: number;
  track: number;
  before: PatternEvent;
  after: PatternEvent;
};

export type EventLocation = {
  patternNo: number;
  patternIndex: number;
  track: number;
};

async function buildEventEditCommand({
  eventLocation,
  buildEvent,
}: {
  eventLocation: EventLocation | null;
  buildEvent: (before: PatternEvent) => PatternEvent;
}): Promise<EditCommand> {
  const { sequence } = useStore.getState();
  const { sequencePosition } = useStore.getState().editorState;
  try {
    const currentPosition = patternGrid.currentPosition();
    const location = eventLocation || {
      patternNo: sequence[sequencePosition],
      patternIndex: currentPosition.patternIndex,
      track: currentPosition.track,
    };
    const currentEvent: PatternEvent = await patternEvents.getEvent(
      location.patternNo,
      location.patternIndex,
      location.track,
    );
    const updatedEvent = buildEvent(currentEvent);
    return {
      apply: async () => {
        if (!eventsEqual(currentEvent, updatedEvent)) {
          await engine.setEvent(
            location.patternNo,
            location.patternIndex,
            location.track,
            updatedEvent,
          );
          useStore.getState().patternRevised();
          return true;
        }
        return false;
      },
      undo: async () => {
        await engine.setEvent(
          location.patternNo,
          location.patternIndex,
          location.track,
          currentEvent,
        );
        useStore.getState().patternRevised();
      },
      undoMessage: messageFn2("setEvent")((location.track + 1).toString(), location.patternIndex.toString()),
    };
  } catch (err) {
    throw err;
  }
}

function buildMultipleEventEditCommand(eventEdits: EventEdit[]): EditCommand {
  return {
    apply: async () => {
      let revised = false;
      for (const edit of eventEdits) {
        if (!eventsEqual(edit.before, edit.after)) {
          await engine.setEvent(
            edit.patternNo,
            edit.patternIndex,
            edit.track,
            edit.after,
          );
          revised = true;
        }
      }
      if (revised) useStore.getState().patternRevised();
      return revised;
    },
    undo: async () => {
      for (const edit of eventEdits) {
        await engine.setEvent(
          edit.patternNo,
          edit.patternIndex,
          edit.track,
          edit.before,
        );
      }
      useStore.getState().patternRevised();
    },
    undoMessage: messageFn("updatePatternEvents")(eventEdits.length.toString()),
  };
}

function eventsEqual(a: PatternEvent, b: PatternEvent): boolean {
  return (
    a.note === b.note &&
    a.sampleNo === b.sampleNo &&
    a.effects.length === b.effects.length &&
    a.effects.every((effect, i) => effectsEqual(effect, b.effects[i]))
  );
}

function effectsEqual(a: Effect, b: Effect): boolean {
  return (
    a.effectCode[0] === b.effectCode[0] &&
    a.effectCode[1] === b.effectCode[1] &&
    a.effectData[0] === b.effectData[0] &&
    a.effectData[1] === b.effectData[1]
  );
}

function copyEffects(effects: Effect[]) {
  let copy: Effect[] = [];
  for (const effect of effects) {
    copy.push({
      effectCode: [...effect.effectCode],
      effectData: [...effect.effectData],
    });
  }
  return copy;
}

function emptyEvent(): PatternEvent {
  return {
    note: 0,
    sampleNo: 0,
    effects: Array.from({ length: 4 }, () => ({
      effectCode: [0, 0],
      effectData: [0, 0],
    })),
  };
}

export const patternEvents = {
  editing: () => {
    return useStore.getState().editorState.editMode === "patternEvents";
  },

  getEvent: async (patternNo: number, patternIndex: number, track: number) =>
    await engine.getEvent(patternNo, patternIndex, track),

  setEventNote: async (note: number) => {
    if (!patternEvents.editing()) return;
    const selectedSample = useStore.getState().selectedInstrument;
    if (selectedSample === null) return;
    const command = await buildEventEditCommand({
      eventLocation: null,
      buildEvent: () => {
        return {
          ...emptyEvent(),
          note: note + 1,
          sampleNo: selectedSample + 1,
        };
      },
    });
    await editor.applyEdit(command);
    patternGrid.moveDown(true);
  },

  setEventSample: async (field: CursorField, value: string) => {
    if (!patternEvents.editing()) return;
    const numberValue = hexadecimal.fromHexDigit(value);
    if (numberValue === null) return;
    const command = await buildEventEditCommand({
      eventLocation: null,
      buildEvent: (currentEvent) => {
        const newSampleNo =
          field.field === "sampleHigh"
            ? (currentEvent.sampleNo & 0xf) + (numberValue << 4)
            : (currentEvent.sampleNo & 0xf0) + numberValue;
        return {
          ...currentEvent,
          sampleNo: newSampleNo,
        };
      },
    });
    await editor.applyEdit(command);
  },

  setEventEffectCode: async (field: CursorField, value: string) => {
    if (!patternEvents.editing()) return;
    if (field.field !== "effectCode1" && field.field !== "effectCode2") return false;
    const numberValue = hexadecimal.fromHexDigit(value);
    if (numberValue === null) return;
    const effectIndex = field.effectIndex;
    const command = await buildEventEditCommand({
      eventLocation: null,
      buildEvent: (currentEvent) => {
        if (effectIndex < 0 || effectIndex >= currentEvent.effects.length) {
          return currentEvent;
        }
        let effects = copyEffects(currentEvent.effects);
        const codeIndex = field.field === "effectCode1" ? 0 : 1;
        effects[effectIndex].effectCode[codeIndex] = numberValue;
        const newEvent = {
          ...currentEvent,
          effects,
        };
        console.log('currentEvent', currentEvent);
        console.log('newEvent', newEvent);
        return newEvent;
      },
    });
    await editor.applyEdit(command);
  },

  setEventEffectData: async (field: CursorField, value: string) => {
    if (!patternEvents.editing()) return;
    if (field.field !== "effectData1" && field.field !== "effectData2")
      return false;
    const numberValue = hexadecimal.fromHexDigit(value);
    if (numberValue === null) return;
    const command = await buildEventEditCommand({
      eventLocation: null,
      buildEvent: (currentEvent) => {
        if (
          field.effectIndex < 0 ||
          field.effectIndex >= currentEvent.effects.length
        ) {
          return currentEvent;
        }
        let effects = copyEffects(currentEvent.effects);
        const dataIndex = field.field === "effectData1" ? 0 : 1;
        effects[field.effectIndex].effectData[dataIndex] = numberValue;
        return {
          ...currentEvent,
          effects,
        };
      },
    });
    await editor.applyEdit(command);
  },

  clearEventField: async () => {
    if (!patternEvents.editing()) return;
    const command = await buildEventEditCommand({
      eventLocation: null,
      buildEvent: (currentEvent) => {
        const cursorField = new Cursor().currentField();
        const field = cursorField.field;
        let effects = copyEffects(currentEvent.effects);
        if (
          field === "effectCode1" ||
          field === "effectCode2" ||
          field === "effectData1" ||
          field === "effectData2"
        ) {
          effects[cursorField.effectIndex].effectCode = [0, 0];
          effects[cursorField.effectIndex].effectData = [0, 0];
        }
        return {
          ...currentEvent,
          note: field === "note" ? 0 : currentEvent.note,
          sampleNo:
            field === "sampleHigh" || field === "sampleLow"
              ? 0
              : currentEvent.sampleNo,
          effects,
        };
      },
    });
    await editor.applyEdit(command);
  },

  clearEvent: async () => {
    if (!patternEvents.editing()) return;
    const command = await buildEventEditCommand({
      eventLocation: null,
      buildEvent: emptyEvent,
    });
    await editor.applyEdit(command);
    patternGrid.moveDown(true);
  },

  clearEvents: async (locations: EventLocation[]) => {
    if (!patternEvents.editing()) return;
    const eventEdits: EventEdit[] = [];
    for (const location of locations) {
      const before = await patternEvents.getEvent(
        location.patternNo,
        location.patternIndex,
        location.track,
      );
      const eventEdit: EventEdit = {
        patternNo: location.patternNo,
        patternIndex: location.patternIndex,
        track: location.track,
        before,
        after: emptyEvent(),
      };
      eventEdits.push(eventEdit);
    }
    const eventEditCommand = buildMultipleEventEditCommand(eventEdits);
    await editor.applyEdit(eventEditCommand);
  },

  setEvents: async (
    events: { location: EventLocation; event: PatternEvent }[],
  ) => {
    if (!patternEvents.editing()) return;
    const eventEdits: EventEdit[] = [];
    for (const { location, event } of events) {
      const before = await patternEvents.getEvent(
        location.patternNo,
        location.patternIndex,
        location.track,
      );
      const eventEdit: EventEdit = {
        patternNo: location.patternNo,
        patternIndex: location.patternIndex,
        track: location.track,
        before,
        after: event,
      };
      eventEdits.push(eventEdit);
    }
    const eventEditCommand = buildMultipleEventEditCommand(eventEdits);
    await editor.applyEdit(eventEditCommand);
  },

  setMultipleEffects: async (effectLane: number, effect: Effect, noteOnsOnly: boolean) => {
    const moduleSequence = useStore.getState().sequence;
    const patternNo = moduleSequence[sequence.currentPosition()];
    const cursorPosition = cursor.currentPosition();
    const selectedBounds = selection.patternSelectionBounds() || {
      top: cursorPosition.patternIndex,
      bottom: cursorPosition.patternIndex,
      left: cursorPosition.track,
      right: cursorPosition.track,
    };
    const updatedEvents: { location: EventLocation; event: PatternEvent }[] = [];
    for (let track = selectedBounds.left; track <= selectedBounds.right; track++) {
      for (let patternIndex = selectedBounds.top; patternIndex <= selectedBounds.bottom; patternIndex++) {
        const event = await patternEvents.getEvent(patternNo, patternIndex, track);
        if (!noteOnsOnly || event.note > 0) {
          const location = {
            patternNo,
            patternIndex,
            track,
          }
          const effects = [ ...event.effects ];
          effects[effectLane] = effect;
          const updatedEvent = {
            ...event,
            effects,
          };
          updatedEvents.push({ location, event: updatedEvent });
        }
      }
    }
    void patternEvents.setEvents(updatedEvents);
  },

  duplicatePatternEvents: async () => {
    const moduleSequence = useStore.getState().sequence;
    const cursorPosition = cursor.currentPosition();
    const selectionBounds = selection.patternSelectionBounds() || {
      top: cursorPosition.patternIndex,
      bottom: cursorPosition.patternIndex,
      left: cursorPosition.track,
      right: cursorPosition.track,
    };
    const patternNo = moduleSequence[sequence.currentPosition()];
    const currentPattern = useStore.getState().currentPattern;
    const numTracks = useStore.getState().module.numTracks;
    const blockHeight = Math.min(
      selectionBounds.bottom - selectionBounds.top + 1,
      currentPattern.lines.length - selectionBounds.top,
    );
    const blockWidth = Math.min(
      selectionBounds.right - selectionBounds.left + 1,
      numTracks - selectionBounds.left,
    );
    if (blockHeight === 0 || blockWidth === 0) {
      // This shouldn't really happen, but if it does, quitting now is the correct thing to do.
      return;
    }
    //
    // Duplicate the selected events.
    //
    let duplicatedEvents: { location: EventLocation; event: PatternEvent }[] = [];
    for (
      let patternIndex = selectionBounds.top;
      patternIndex <= selectionBounds.bottom &&
      patternIndex < currentPattern.lines.length;
      patternIndex++
    ) {
      for (
        let track = selectionBounds.left;
        track <= selectionBounds.right && track < numTracks;
        track++
      ) {
        const event = await patternEvents.getEvent(patternNo, patternIndex, track);
        if (patternIndex + blockHeight < currentPattern.lines.length) {
          const location: EventLocation = {
            patternNo,
            patternIndex: patternIndex + blockHeight,
            track,
          };
          duplicatedEvents.push({ location, event });
        }
      }
    }
    if (duplicatedEvents.length == 0) {
      return;
    }
    await patternEvents.setEvents(duplicatedEvents);
    //
    // Now move the selection and cursor down by an amount equal to the selection block height.
    //
    selection.movePatternSelection(blockHeight);
    patternGrid.moveTo({
      track: cursorPosition.track,
      patternIndex: Math.min(cursorPosition.patternIndex + blockHeight, currentPattern.lines.length - 1),
    });
  },
};
