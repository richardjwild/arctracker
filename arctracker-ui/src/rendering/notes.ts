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

const noteStrings = [
  "–––",
  "C0",
  "C♯0",
  "D0",
  "D♯0",
  "E0",
  "F0",
  "F♯0",
  "G0",
  "G♯0",
  "A0",
  "A♯0",
  "B0",
  "C1",
  "C♯1",
  "D1",
  "D♯1",
  "E1",
  "F1",
  "F♯1",
  "G1",
  "G♯1",
  "A1",
  "A♯1",
  "B1",
  "C2",
  "C♯2",
  "D2",
  "D♯2",
  "E2",
  "F2",
  "F♯2",
  "G2",
  "G♯2",
  "A2",
  "A♯2",
  "B2",
  "C3",
  "C♯3",
  "D3",
  "D♯3",
  "E3",
  "F3",
  "F♯3",
  "G3",
  "G♯3",
  "A3",
  "A♯3",
  "B3",
  "C4",
  "C♯4",
  "D4",
  "D♯4",
  "E4",
  "F4",
  "F♯4",
  "G4",
  "G♯4",
  "A4",
  "A♯4",
  "B4",
];

export const notes = {
  toString(note: number) {
    return (note < 0 || note >= noteStrings.length) ? "!!!" : noteStrings[note];
  },

  inRange: (note: number) => note >= 0 && note < noteStrings.length,

  allNotes: (): string[] => {
    let notes = [...noteStrings];
    notes.splice(0, 1);
    return notes;
  }
}
