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

import { editor } from "../editing/editor.ts";
import { alerting } from "../alerting/alert.ts";
import { message, messageFn } from "../language/messages.ts";
import { appConfig } from "../config/appConfig.ts";
import { engine } from "../engine/engine.ts";

let exiting = false;

async function saveConfigAndExit() {
  try {
    await appConfig.save();
  } catch (err) {
    await alerting.showError(messageFn("errorSavingConfig")(err as string));
  } finally {
    await engine.exitSuccessfully();
  }
}

export default async function exitArctracker() {
  if (exiting) {
    // Prevent duplicate dialogs if the user presses Cmd+Q repeatedly.
    return;
  }
  exiting = true;
  try {
    if (!editor.hasUnsavedChanges()) {
      await saveConfigAndExit();
      return;
    }
    const proceed = await alerting.askConfirmation(message("unsavedChanges"));
    if (proceed) {
      await saveConfigAndExit();
      return;
    }
  } finally {
    exiting = false;
  }
}
