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

import { PatternEvent } from "./patternEvents.ts";

export type SelectionType = "patternEventSelection" | "track" | "pattern";

export type PatternEventBlock = {
  width: number;
  height: number;
  events: PatternEvent[][];
}

export type PasteBufferObjectType =
  | { type: SelectionType; block: PatternEventBlock };
