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
import { useEffect } from "react";
import { poller } from "../polling/poller.ts";
import { audioExport } from "../audioExport/audioExport.ts";

export default function useExportMonitoring() {
  const { exportMonitoring, exportState } = useStore(
    (state) => state,
  );

  useEffect(() => {
    if (exportState) audioExport.handleStateChange(exportState);
  }, [exportState]);

  useEffect(() => {
    if (exportMonitoring) {
      return poller.registerPoller(audioExport.poller);
    }
  }, [exportMonitoring]);
}
