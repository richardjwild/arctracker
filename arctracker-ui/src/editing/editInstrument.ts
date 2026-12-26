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

import { useStore } from "../store/useStore";
import { engine, InstrumentUpdate } from "../engine/engine.ts";
import { EditCommand, editor } from "./editor.ts";
import { AUDIO_EXPORT_EXTENSION, filePicker } from "../filesystem/filePicker.ts";
import { alerting } from "../alerting/alert.ts";
import { message, messageFn } from "../language/messages.ts";
import { userMessages } from "../messages/userMessages.ts";
import { hexadecimal } from "../rendering/hexadecimal.ts";

export const MaxInstrumentSlots = 255;

export type SampleSlice = {
  id: number;
  offset: number;
  length: number;
};

export type Instrument = {
  assigned: boolean;
  name: string;
  defaultVolume: number;
  transpose: number;
  repeats: boolean;
  repeatStart: number;
  repeatEnd: number;
  sample: Sample;
  sampleSlices: SampleSlice[];
};

export type Sample = {
  sampleIndex: number;
  sampleLength: number;
  sampleRate: number;
  baseNote: number;
  fineTuning: number;
};

export const SampleNameMaxLength = 33;

export function emptyInstrument(): Instrument {
  return {
    name: "",
    assigned: false,
    defaultVolume: 255,
    transpose: 0,
    repeats: false,
    repeatStart: 0,
    repeatEnd: 0,
    sample: {
      sampleIndex: 0,
      sampleLength: 0,
      sampleRate: 0,
      baseNote: 24,
      fineTuning: 0,
    },
    sampleSlices: [],
  };
}

async function selectInstrument(instrumentNumber: number) {
  const { setSelectedInstrument } = useStore.getState();
  if (editInstrument.draftInstrumentModified())
    await editInstrument.restoreInstrument();
  setSelectedInstrument(instrumentNumber);
}

function ensureSelectedInstrumentValid() {
  let selectedInstrument = useStore.getState().selectedInstrument;
  if (selectedInstrument === null) return;
  const { module, setSelectedInstrument } = useStore.getState();
  if (module.instruments.length === 0)
    setSelectedInstrument(null);
  if (selectedInstrument >= module.instruments.length)
    setSelectedInstrument(module.instruments.length - 1);
}

export const editInstrument = {
  instrumentEditing: () => {
    return useStore.getState().editorState.editMode === "instrument";
  },

  firstInstrument: () => {
    const instruments = useStore.getState().module.instruments;
    if (instruments.length > 0)
      void selectInstrument(0);
  },

  lastInstrument: () => {
    const instruments = useStore.getState().module.instruments;
    if (instruments.length > 0)
      void selectInstrument(instruments.length - 1);
  },

  nextInstrument: () => {
    const instruments = useStore.getState().module.instruments;
    const { selectedInstrument } = useStore.getState();
    if (
      selectedInstrument !== null &&
      selectedInstrument < instruments.length - 1
    )
      void selectInstrument(selectedInstrument + 1);
  },

  previousInstrument: () => {
    const { selectedInstrument } = useStore.getState();
    if (selectedInstrument !== null && selectedInstrument > 0)
      void selectInstrument(selectedInstrument - 1);
  },

  showDialog: () => {
    if (useStore.getState().module.instruments.length < MaxInstrumentSlots)
      editor.setEditMode("instrument");
  },

  auditionInstrument: async () => {
    const {
      draftInstrument,
      selectedInstrument,
    } = useStore.getState();
    if (selectedInstrument === null) return;
    const update: InstrumentUpdate = {
      assigned: draftInstrument.assigned,
      name: draftInstrument.name,
      defaultVolume: draftInstrument.defaultVolume,
      transpose: draftInstrument.transpose,
      repeats: draftInstrument.repeats,
      repeatStart: draftInstrument.repeatStart,
      repeatEnd: draftInstrument.repeatEnd,
      sampleIndex: draftInstrument.sample.sampleIndex,
      baseNote: draftInstrument.sample.baseNote,
      fineTuning: draftInstrument.sample.fineTuning,
    };
    void engine.updateInstrument(selectedInstrument, update);
  },

  updateInstrument: async () => {
    const { selectedInstrument, draftInstrument } = useStore.getState();
    if (selectedInstrument === null) return;
    const instruments = useStore.getState().module.instruments;
    const instrument = instruments[selectedInstrument] || emptyInstrument();
    const before: InstrumentUpdate = {
      assigned: instrument.assigned,
      name: instrument.name,
      defaultVolume: instrument.defaultVolume,
      transpose: instrument.transpose,
      repeats: instrument.repeats,
      repeatStart: instrument.repeatStart,
      repeatEnd: instrument.repeatEnd,
      sampleIndex: instrument.sample.sampleIndex,
      baseNote: instrument.sample.baseNote,
      fineTuning: instrument.sample.fineTuning,
    };
    const after: InstrumentUpdate = {
      assigned: draftInstrument.assigned,
      name: draftInstrument.name,
      defaultVolume: draftInstrument.defaultVolume,
      transpose: draftInstrument.transpose,
      repeats: draftInstrument.repeats,
      repeatStart: draftInstrument.repeatStart,
      repeatEnd: draftInstrument.repeatEnd,
      sampleIndex: draftInstrument.sample.sampleIndex,
      baseNote: draftInstrument.sample.baseNote,
      fineTuning: draftInstrument.sample.fineTuning,
    };
    const editCommand: EditCommand = {
      apply: async () => {
        await engine.updateInstrument(selectedInstrument, after);
        useStore.getState().setInstrument(selectedInstrument, draftInstrument);
        return true;
      },
      undo: async () => {
        await engine.updateInstrument(selectedInstrument, before);
        useStore.getState().setInstrument(selectedInstrument, instrument);
      },
      undoMessage: messageFn("updateInstrument")(hexadecimal.toHex(selectedInstrument + 1, 2)),
    };
    await editor.applyEdit(editCommand);
    ensureSelectedInstrumentValid();
  },

  draftInstrumentModified: (): boolean => {
    const selectedInstrument = useStore.getState().selectedInstrument;
    if (selectedInstrument === null) return false;
    const instrument =
      useStore.getState().module.instruments[selectedInstrument];
    const draftInstrument = useStore.getState().draftInstrument;
    if (instrument === undefined) return false;
    if (instrument.assigned !== draftInstrument.assigned) return true;
    if (instrument.name !== draftInstrument.name) return true;
    if (instrument.defaultVolume !== draftInstrument.defaultVolume) return true;
    if (instrument.transpose !== draftInstrument.transpose) return true;
    if (instrument.repeats !== draftInstrument.repeats) return true;
    if (instrument.repeatStart !== draftInstrument.repeatStart) return true;
    if (instrument.repeatEnd !== draftInstrument.repeatEnd) return true;
    if (instrument.sample.sampleIndex !== draftInstrument.sample.sampleIndex) return true;
    if (instrument.sample.baseNote !== draftInstrument.sample.baseNote) return true;
    return instrument.sample.fineTuning !== draftInstrument.sample.fineTuning;
  },

  restoreInstrument: async () => {
    const selectedInstrument = useStore.getState().selectedInstrument;
    if (selectedInstrument === null) return;
    const instrument =
      useStore.getState().module.instruments[selectedInstrument];
    if (!instrument) return;
    const update: InstrumentUpdate = {
      assigned: instrument.assigned,
      name: instrument.name,
      defaultVolume: instrument.defaultVolume,
      transpose: instrument.transpose,
      repeats: instrument.repeats,
      repeatStart: instrument.repeatStart,
      repeatEnd: instrument.repeatEnd,
      sampleIndex: instrument.sample.sampleIndex,
      baseNote: instrument.sample.baseNote,
      fineTuning: instrument.sample.fineTuning,
    };
    await engine.updateInstrument(selectedInstrument, update);
    ensureSelectedInstrumentValid();
  },

  loadSample: async () => {
    if (!editInstrument.instrumentEditing()) return;
    const { draftInstrument, setDraftInstrument } = useStore.getState();
    const path = await filePicker.chooseFileToOpen(["wav"], message("audioFileFilterDescription"));
    if (!path) return;
    try {
      const sample = await engine.loadSample(path);
      const updatedDraft = {
        ...draftInstrument,
        name: filePicker.leafName(path).substring(0, SampleNameMaxLength),
        assigned: true,
        defaultVolume: 255,
        transpose: 0,
        repeats: false,
        repeatOffset: 0,
        repeatLength: 0,
        sample,
      };
      setDraftInstrument(updatedDraft);
      void editInstrument.auditionInstrument();
    } catch (e) {
      void alerting.showErrorWithContext(message("sampleLoadFailed"), e as string);
    }
  },

  deleteSample: () => {
    if (!editInstrument.instrumentEditing()) return;
    const { setDraftInstrument } = useStore.getState();
    setDraftInstrument(emptyInstrument());
  },

  exportSample: async () => {
    const selectedInstrument = useStore.getState().selectedInstrument;
    if (selectedInstrument == null) return;
    const module = useStore.getState().module;
    const proposedFilename = filePicker.sanitiseFilename(module.instruments[selectedInstrument].name);
    const filePath = await filePicker.chooseFileToSave(
      message("exportSampleTitle"),
      proposedFilename,
      [AUDIO_EXPORT_EXTENSION],
      message("audioFileFilterDescription")
    );
    if (!filePath) return;
    try {
      await engine.exportSample(selectedInstrument, filePath);
      userMessages.logMessage({
        type: "info",
        message: message("exportSampleSucceeded"),
      })
    } catch (err) {
      void alerting.showError(err as string);
    }
  },

  closeDialog: () => {
    editor.restorePreviousEditMode();
  },
};
