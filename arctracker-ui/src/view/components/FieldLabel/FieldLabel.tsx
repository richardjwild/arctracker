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

import './FieldLabel.css'

export default function FieldLabel({
  text,
  className,
  associatedField,
  hotkey,
}: {
  text: string;
  className?: string;
  associatedField?: string;
  hotkey?: number;
}) {
  return (
    <div className={`${className} padded fieldLabel`}>
      {hotkey && <div className="hotKey">{hotkey}</div>}
      <label htmlFor={associatedField}>{text}</label>
    </div>
  );
}
