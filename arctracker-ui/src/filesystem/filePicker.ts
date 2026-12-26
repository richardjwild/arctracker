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

import { open, save } from "@tauri-apps/plugin-dialog";

export const TRACKER_MODFILE_EXTENSION = "musx";
export const DESKTOP_TRACKER_MODFILE_EXTENSION = "dskt";
export const ARCTRACKER_MODFILE_EXTENSION = "arctm";
export const SOUNDTRACKER_MODFILE_EXTENSION = "mod";
export const AUDIO_EXPORT_EXTENSION = "wav";

const caseVariants = (extension: string): string[] =>
  [...extension].reduce<string[]>(
    (variants, c) =>
      variants.flatMap((prefix) => [
        prefix + c.toLowerCase(),
        prefix + c.toUpperCase(),
      ]),
    [""],
  );

export const filePicker = {
  chooseFileToOpen: async (
    filteredExtensions: string[],
    filterName: string,
  ) => {
    const selected = await open({
      multiple: false,
      filters: [
        {
          name: filterName,
          extensions: filteredExtensions.flatMap(caseVariants),
        },
      ],
    });
    if (!selected || Array.isArray(selected)) {
      return null;
    }
    return selected;
  },

  chooseFileToSave: async (
    title: string,
    defaultPath: string | undefined,
    filteredExtensions: string[],
    filterName: string,
  ) => {
    return await save({
      title,
      defaultPath,
      filters: [
        {
          name: filterName,
          extensions: filteredExtensions,
        },
      ],
    });
  },

  leafName: (path: string): string => {
    return (
      path
        .split(/[\\/]/)
        .pop()
        ?.replace(/\.[^.]+$/, "") ?? ""
    );
  },

  sanitiseFilename: (filename: string): string =>
    filename.replace(/[<>:"/\\|?*\x00-\x1F]+/g, "_").replace(/[ .]+$/, ""),
};
