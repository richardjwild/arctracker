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
import {
  filePicker,
  ARCTRACKER_MODFILE_EXTENSION,
  DESKTOP_TRACKER_MODFILE_EXTENSION,
  TRACKER_MODFILE_EXTENSION, SOUNDTRACKER_MODFILE_EXTENSION
} from "../filesystem/filePicker.ts";
import { alerting } from "../alerting/alert.ts";
import { editor } from "../editing/editor.ts";
import { commands } from "../control/commands.ts";
import { Instrument } from "../editing/editInstrument.ts";
import { message, messageFn } from "../language/messages.ts";
import { appConfig } from "../config/appConfig.ts";
import { InterpolationType, VolumeMappingType } from "../editing/moduleMetaData.ts";
import { userMessages } from "../messages/userMessages.ts";

export const MaxTrackCount = 256;

export type Module = {
  fileName: string | null;
  name: string;
  author: string;
  numTracks: number;
  numPatterns: number;
  patternLengths: number[];
  tuneLength: number;
  instruments: Instrument[];
  masterGain: number;
  defaultPatternLength: number;
  linesPerBeat: number;
  beatsPerMinute: number;
  interpolationType: InterpolationType;
  volumeMapping: VolumeMappingType;
  relativePitchBend: boolean;
};

export type NewModuleParams = {
  numTracks: number;
  defaultPatternLength: number;
  linesPerBeat: number;
  beatsPerMinute: number;
  author: string;
};

export type FormatType = "ARCTM" | "MUSX" | "DSKT" | "MOD";

async function okToDiscardModule() {
  if (!editor.hasUnsavedChanges()) return true;
  return await alerting.askConfirmation(message("unsavedChanges"));
}

async function loadModule(filePath: string) {
  const { setLoadingModule, replaceModule } = useStore.getState();
  try {
    let module = await engine.loadModule(filePath);
    if (module) {
      module.fileName = filePath;
      replaceModule(module);
      userMessages.logMessage({
        type: "info",
        message: messageFn("moduleLoadedSuccessfully")(module.fileName),
      });
    }
  } catch (err) {
    throw err;
  } finally {
    setLoadingModule(false);
  }
}

async function saveModule(filePath: string) {
  try {
    await engine.saveModule(filePath, "ARCTM");
    useStore.getState().setModuleFilename(filePath);
    editor.allChangesSaved();
    userMessages.logMessage({
      type: "info",
      message: messageFn("moduleSavedSuccessfully")(filePath),
    });
  } catch (err) {
    void alerting.showError(err as string);
  }
}

export const module = {
  getCurrent: async () => {
    engine
      .getCurrentModule()
      .then((module) => useStore.getState().replaceModule(module));
  },

  selectAndLoad: async (): Promise<boolean> => {
    if (!(await okToDiscardModule())) return false;
    try {
      const selected = await filePicker.chooseFileToOpen(
        [
          ARCTRACKER_MODFILE_EXTENSION,
          TRACKER_MODFILE_EXTENSION,
          DESKTOP_TRACKER_MODFILE_EXTENSION,
          SOUNDTRACKER_MODFILE_EXTENSION,
        ],
        message("moduleFileFilterDescription"),
      );
      if (selected) {
        await loadModule(selected);
      }
      return true;
    } catch (err) {
      await alerting.showError(err as string);
      return false;
    }
  },

  load: async (file: string): Promise<boolean> => {
    if (!(await okToDiscardModule())) return false;
    try {
      await loadModule(file);
      return true;
    } catch (err) {
      await alerting.showError(err as string);
      return false;
    }
  },

  save: async () => {
    const module = useStore.getState().module;
    if (
      module.fileName &&
      module.fileName.endsWith(`.${ARCTRACKER_MODFILE_EXTENSION}`)
    ) {
      await saveModule(module.fileName);
    } else {
      commands.saveModuleAs();
    }
  },

  saveAs: async () => {
    const module = useStore.getState().module;
    const defaultPath = await engine.defaultSavePath(
      module.fileName || module.name,
    );
    const filePath = await filePicker.chooseFileToSave(
      message("saveModuleTitle"),
      defaultPath,
      [ARCTRACKER_MODFILE_EXTENSION],
      message("moduleFileFilterDescription")
    );
    if (!filePath) return;
    await saveModule(filePath);
  },

  create: async (usingDefaults: boolean): Promise<boolean> => {
    if (!(await okToDiscardModule())) return false;
    const config = appConfig.get();
    const params: NewModuleParams = {
      numTracks: config.defaultTrackCount,
      defaultPatternLength: config.defaultPatternLength,
      linesPerBeat: config.defaultLinesPerBeat,
      beatsPerMinute: config.defaultBeatsPerMinute,
      author: config.defaultAuthorName || "",
    }
    try {
      const newModule = usingDefaults
        ? await engine.createModuleUsingDefaults(params)
        : await engine.createModule();
      if (newModule) {
        useStore.getState().replaceModule(newModule);
        editor.newModuleLoaded();
        userMessages.logMessage({
          type: "info",
          message: message("moduleCreatedSuccessfully"),
        });
      }
      return true;
    } catch (err) {
      await alerting.showError(err as string);
      return false;
    }
  },

  editTrackCount: () => editor.setEditMode("trackCount"),

  setTrackCount: async (trackCount: number) => {
    const module = useStore.getState().module;
    const currentTracks = module.numTracks;
    if (currentTracks !== trackCount) {
      void editor.applyEdit({
        apply: async () => {
          await engine.setNumTracks(trackCount, true);
          useStore.getState().updateTracks(trackCount);
          return true;
        },
        undo: async () => {
          const trackCountWasIncreased: boolean = currentTracks < trackCount;
          await engine.setNumTracks(currentTracks, trackCountWasIncreased);
          useStore.getState().updateTracks(currentTracks);
        },
        undoMessage: messageFn("setTrackCount")(trackCount.toString()),
      });
    }
    editor.restorePreviousEditMode();
  },
};
