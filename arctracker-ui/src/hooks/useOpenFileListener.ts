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

import { useEffect } from "react";
import { listen } from "@tauri-apps/api/event";
import { engine } from "../engine/engine.ts";
import { commands } from "../control/commands.ts";

export function useOpenFileListener(ready: boolean) {
  useEffect(() => {
    if (!ready) return;
    let unlisten: (() => void) | undefined;
    let cancelled = false;

    const handleOpenRequest = async () => {
      const path = await engine.takePendingOpenRequest();
      if (path) {
        commands.loadSpecifiedFile(path);
      }
    };

    void listen("open-requested-files", () => {
      void handleOpenRequest();
    }).then((fn) => {
      if (cancelled) {
        fn();
      } else {
        unlisten = fn;
        // Listener is now active. Check for a request that arrived before it was registered.
        void handleOpenRequest();
      }
    });

    return () => {
      cancelled = true;
      unlisten?.();
    };
  }, [ready]);
}