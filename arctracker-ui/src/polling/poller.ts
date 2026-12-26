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

export type AppPoller = () => void | Promise<void>;

const pollers = new Map<AppPoller, boolean>();
let running = false;

function poll() {
  for (const poller of pollers.keys()) {
    void runPoller(poller);
  }
  if (running) setTimeout(poll, 20);
}

async function runPoller(poller: AppPoller) {
  if (pollers.get(poller)) return;
  pollers.set(poller, true);
  try {
    await poller();
  } finally {
    if (pollers.has(poller)) {
      pollers.set(poller, false);
    }
  }
}

export const poller = {
  registerPoller: (poller: AppPoller) => {
    pollers.set(poller, false);
    return () => {
      pollers.delete(poller);
    };
  },

  start: () => {
    if (running) return;
    running = true;
    poll();
  },

  stop: () => {
    running = false;
  },
};
