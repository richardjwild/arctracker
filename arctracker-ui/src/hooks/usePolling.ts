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
import { poller } from "../polling/poller.ts";
import { controller } from "../control/controller.ts";
import { player } from "../player/player.ts";

export default function usePolling() {
  useEffect(() => {
    const deregisterAll = [
      poller.registerPoller(controller.commandPoller),
      poller.registerPoller(player.snapshotPoller),
      poller.registerPoller(player.eventsPoller),
    ];
    poller.start();
    return () => {
      for (const deregister of deregisterAll) deregister();
      poller.stop();
    };
  }, []);
}
