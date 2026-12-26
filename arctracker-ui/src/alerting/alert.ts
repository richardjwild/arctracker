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

import { ask, message } from "@tauri-apps/plugin-dialog";

export const alerting = {
  showError: async (errorMessage: string) => {
    return await message(
      errorMessage,
      {
        title: "Arctracker",
        kind: "error",
      },
    )
  },

  showErrorWithContext: async (errorMessage: string, errorContext: string) => {
    return await message(
      `${errorMessage} (${errorContext})`,
      {
        title: "Arctracker",
        kind: "error",
      },
    )
  },

  showInfo: async (infoMessage: string) => {
    return await message(
      infoMessage,
      {
        title: "Arctracker",
        kind: "info",
      },
    )
  },

  askConfirmation: async (question: string) => {
    return await ask(
      question,
      {
        title: "Arctracker",
        kind: "warning"
      }
    );
  },
};
