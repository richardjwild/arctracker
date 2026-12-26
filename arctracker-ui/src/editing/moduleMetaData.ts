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
import { engine } from "../engine/engine.ts";
import { useStore } from "../store/useStore.ts";
import { message } from "../language/messages.ts";

export type InterpolationType = "ARCTRACKER" | "ARCHIMEDES";

export type VolumeMappingType = "ARCHIMEDES" | "AMIGA";

export type ModuleMetaData = {
  moduleName: string;
  author: string;
  defaultPatternLength: number;
  interpolationType: InterpolationType;
  volumeMappingType: VolumeMappingType;
  relativePitchBend: boolean;
};

export const moduleMetaData = {
  editing: () => useStore.getState().editorState.editMode === "moduleMetaData",

  showDialog: () => {
    editor.setEditMode("moduleMetaData");
  },

  hideDialog: () => {
    editor.restorePreviousEditMode();
  },

  setModuleMetaData() {
    const module = useStore.getState().module;
    const draftModuleMetaData = useStore.getState().draftModuleMetaData;
    if (!draftModuleMetaData) return;
    if (
      module.name === draftModuleMetaData.moduleName &&
      module.author === draftModuleMetaData.author &&
      module.defaultPatternLength === draftModuleMetaData.defaultPatternLength &&
      module.interpolationType === draftModuleMetaData.interpolationType &&
      module.volumeMapping === draftModuleMetaData.volumeMappingType &&
      module.relativePitchBend === draftModuleMetaData.relativePitchBend
    )
      return;
    void editor.applyEdit({
      apply: async () => {
        await engine.setModuleMetaData(
          draftModuleMetaData.moduleName,
          draftModuleMetaData.author,
          draftModuleMetaData.defaultPatternLength,
          draftModuleMetaData.interpolationType,
          draftModuleMetaData.volumeMappingType,
          draftModuleMetaData.relativePitchBend,
        );
        useStore.getState().setModuleMetaData(
          draftModuleMetaData.moduleName,
          draftModuleMetaData.author,
          draftModuleMetaData.defaultPatternLength,
          draftModuleMetaData.interpolationType,
          draftModuleMetaData.volumeMappingType,
          draftModuleMetaData.relativePitchBend,
        );
        return true;
      },
      undo: async () => {
        await engine.setModuleMetaData(
          module.name,
          module.author,
          module.defaultPatternLength,
          module.interpolationType,
          module.volumeMapping,
          module.relativePitchBend,
        );
        useStore.getState().setModuleMetaData(
          module.name,
          module.author,
          module.defaultPatternLength,
          module.interpolationType,
          module.volumeMapping,
          module.relativePitchBend,
        );
      },
      undoMessage: message("updateModuleMetadata"),
    });
  },
};
