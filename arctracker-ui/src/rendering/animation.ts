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

export type Renderer = (timestamp: number) => void;

const renderers = new Set<Renderer>();
let running = false;

function frame(timestamp: number) {
  for (const renderer of renderers) {
    renderer(timestamp);
  }
  if (running) requestAnimationFrame(frame);
}

export const animation = {
  registerRenderer: (renderer: Renderer) => {
    renderers.add(renderer);
    return () => {
      renderers.delete(renderer);
    };
  },

  start: () => {
    if (running) return;
    running = true;
    requestAnimationFrame(frame);
  },

  stop: () => {
    running = false;
  },
};
