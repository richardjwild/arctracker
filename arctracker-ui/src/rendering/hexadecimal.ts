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

export const hexadecimal = {
  fromHexDigit: (digitStr: string): number | null => {
    if (!/^[0-9A-F]$/i.test(digitStr)) return null;
    return parseInt(digitStr, 16);
  },

  fromHex: (s: string): number | null => {
    const n = parseInt(s, 16);
    if (isNaN(n)) return null;
    return n;
  },

  toHex: (n: number, digits: number = 1): string => {
    return n.toString(16).padStart(digits, "0").toUpperCase();
  },
}
