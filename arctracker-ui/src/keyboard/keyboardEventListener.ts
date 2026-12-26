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

import { pianoKeyHandler } from "./pianoKeys.ts";
import { KeyHandler } from "./keyHandler.ts";
import { keyBinding } from "./keyBinding.ts";

const registeredHandlers = new Set<KeyHandler>();

export const registerKeyHandler = (handler: KeyHandler) => {
  registeredHandlers.add(handler);
  return () => {
    registeredHandlers.delete(handler);
  };
}

export const keyboardEventListener = (e: KeyboardEvent) => {
  //
  // Make sure we don't prevent <select>, <input type='text'>, <input type='range'>, <input type='radio'> from being
  // focused. Also, disable all key bindings while the element has focus, except for Enter, Tab, and Escape, which we
  // are configuring here to blur out of the focussed element.
  //
  if (
    e.target instanceof HTMLSelectElement ||
    (e.target instanceof HTMLInputElement &&
      (e.target.type === "text" || e.target.type === "range" || e.target.type === "radio"))
  ) {
    if (e.code === "Enter" || e.code === "Escape" || e.code === "Tab") {
      e.preventDefault();
      e.target.blur();
    }
    return;
  }
  //
  // Handle piano key presses on the keyboard. These are: ZSXDCVGBHNJM (lower octave), Q2W3ER5T6Y7U (upper octave).
  //
  if (pianoKeyHandler.handleRealtimePianoInput(e)) {
    e.preventDefault();
    return;
  }
  //
  // Now test the contextual key handlers that are registered/deregistered on the fly by dialogue boxes.
  //
  for (const registeredHandler of registeredHandlers) {
    if (registeredHandler(e)) {
      e.preventDefault();
      return;
    }
  }
  //
  // Finally, if none of the above handled the keyboard event, test whether any of the global bindings match it.
  //
  if (keyBinding.handleKey(e)) {
    e.preventDefault();
    return;
  }
};
