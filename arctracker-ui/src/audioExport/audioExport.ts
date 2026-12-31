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
  AUDIO_EXPORT_EXTENSION,
} from "../filesystem/filePicker.ts";
import { alerting } from "../alerting/alert.ts";
import { message, messageFn } from "../language/messages.ts";
import { userMessages } from "../messages/userMessages.ts";

const ExportSampleRate = 44100;

export type ExportState = {
  running: boolean;
  percentComplete: number;
  failed: boolean;
  errorMessage: string;
}

const { setExportState, setExportMonitoring } = useStore.getState();

function handleExportError(errorMessage: string) {
  alerting.showErrorWithContext(message("exportAudioFailed"), errorMessage).then(() => {
    setExportMonitoring(false);
  });
}

export const audioExport = {
  start: async () => {
    const defaultExportPath = await getDefaultExportPath();
    const filePath = await filePicker.chooseFileToSave(
      message("exportAudioTitle"),
      defaultExportPath,
      [AUDIO_EXPORT_EXTENSION],
      message("audioFileFilterDescription")
    );
    if (!filePath) return;
    setExportMonitoring(true);
    try {
      await engine.exportAudio(filePath, ExportSampleRate);
    } catch (err) {
      setExportMonitoring(false);
      await alerting.showError(err as string);
    }
  },

  handleStateChange: (exportState: ExportState) => {
    if (!exportState.running) {
      setExportMonitoring(false);
      void engine.exportCleanup();
      if (exportState.failed) {
        void alerting.showError(messageFn("audioExportFailed")(exportState.errorMessage));
      } else {
        userMessages.logMessage({
          type: "info",
          message: message("audioExportComplete"),
        });
      }
    }
  },

  poller: () => {
    engine.getExportState().then((state) => setExportState(state));
    engine.pollExportEvents().then((events) => {
      for (const event of events) {
        switch (event.eventType) {
          case "PlayerError":
            handleExportError(event.data.error_message);
            return; // No point trying to handle any other events.
        }
      }
    });
  },
};

async function getDefaultExportPath() {
  const moduleFileName = useStore.getState().module.fileName;
  return moduleFileName
    ? await engine.defaultExportPath(moduleFileName)
    : undefined;
}
