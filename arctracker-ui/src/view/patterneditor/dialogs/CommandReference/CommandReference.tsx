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

import { message } from "../../../../language/messages.ts";
import "./CommandReference.css";
import Modal from "../../../components/Modal/Modal.tsx";
import { useStore } from "../../../../store/useStore.ts";
import { commands } from "../../../../control/commands.ts";
import { KeyHandler } from "../../../../keyboard/keyHandler.ts";
import { useKeyboardHandler } from "../../../../hooks/useKeyboardHandler.ts";

const commandsColumn1 = [
  [" 1", message("command01")],
  [" 2", message("command02")],
  [" 3", message("command03")],
  [" 4", message("command04")],
  [" 5", message("command05")],
  [" 6", message("command06")],
  [" 7", message("command07")],
  [" 8", message("command08")],
  [" 9", message("command09")],
  [" A", message("command0A")],
  [" B", message("command0B")],
  [" C", message("command0C")],
  [" D", message("command0D")],
  [" F", message("command0F")],
  ["10", message("command10")],
  ["12", message("command12")],
];

const commandsColumn2 = [
  ["18", message("command18")],
  ["1E", message("command1E")],
  ["E0", message("commandE0")],
  ["E1", message("commandE1")],
  ["E2", message("commandE2")],
  ["E3", message("commandE3")],
  ["E4", message("commandE4")],
  ["E6", message("commandE6")],
  ["E7", message("commandE7")],
  ["E8", message("commandE8")],
  ["E9", message("commandE9")],
  ["EA", message("commandEA")],
  ["EB", message("commandEB")],
  ["EC", message("commandEC")],
  ["ED", message("commandED")],
  ["EE", message("commandEE")],
];

export default function CommandReference() {
  const keyHandler: KeyHandler = (e) => {
    if (e.code === 'Escape') {
      commands.hideCommandReference();
      return true;
    }
    return false;
  };

  const visible = useStore((state) => state.commandReferenceVisible);
  useKeyboardHandler(keyHandler, visible);

  if (!visible) return null;
  return (
    <Modal className="commandReference">
      <h1>{message("commandReferenceTitle")}</h1>
      <div className="commandList uiArea padded rounded">
        {[commandsColumn1, commandsColumn2].map((commands, column) => (
          <div key={column} className="commandListColumn">
            {commands.map(([command, description]) => (
              <p key={command}>
                <span className="command"><pre>{command}</pre></span>
                <span className="description">{description}</span>
              </p>
            ))}
          </div>
        ))}
      </div>
    </Modal>
  );
}
