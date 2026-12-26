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

import { useStore } from "../../../../store/useStore.ts";
import Modal from "../../../components/Modal/Modal.tsx";
import "./ExportDialog.css";
import { message } from "../../../../language/messages.ts";

export default function ExportDialog() {
  const exportMonitoring = useStore((s) => s.exportMonitoring);
  const exportState = useStore((s) => s.exportState);

  if (!exportMonitoring || !exportState) {
    return null;
  }

  return (
    <Modal className="audioExportState">
      <div>{message("exportingAudioMessage")}</div>
      <progress value={exportState.percentComplete} max={100} />
    </Modal>
  );
}
