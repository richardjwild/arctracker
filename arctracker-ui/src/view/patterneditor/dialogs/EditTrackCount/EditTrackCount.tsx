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

import Modal from "../../../components/Modal/Modal.tsx";
import { commands } from "../../../../control/commands.ts";
import { useEffect, useRef, useState } from "react";
import { alerting } from "../../../../alerting/alert.ts";
import { useStore } from "../../../../store/useStore.ts";
import "./EditTrackCount.css";
import { message } from "../../../../language/messages.ts";
import {
  getSpinnerKeyboardEventHandler,
  SpinnerButtons,
} from "../../../components/SpinnerButtons/SpinnerButtons.tsx";
import { editor } from "../../../../editing/editor.ts";
import { MaxTrackCount } from "../../../../module/module.ts";

export default function EditTrackCount() {
  const editingTrackCount =
    useStore((state) => state.editorState.editMode) === "trackCount";
  const [inputTrackCount, setInputTrackCount] = useState("");
  const module = useStore((state) => state.module);
  const trackCountInputRef = useRef<HTMLInputElement>(null);
  useEffect(() => {
    if (!editingTrackCount) return;
    setInputTrackCount(module.numTracks.toString());
    trackCountInputRef.current?.focus();
  }, [editingTrackCount]);

  const validateTrackCount = (): number | null => {
    const trackCount = Number(inputTrackCount);
    if (
      Number.isInteger(trackCount) &&
      trackCount >= 1 &&
      trackCount <= MaxTrackCount
    ) {
      return trackCount;
    } else {
      return null;
    }
  };

  const incrementTrackCount = () => {
    const trackCount = Number(inputTrackCount);
    if (trackCount === MaxTrackCount) return;
    setInputTrackCount((trackCount + 1).toString());
  };

  const decrementTrackCount = () => {
    const trackCount = Number(inputTrackCount);
    if (trackCount === 1) return;
    setInputTrackCount((trackCount - 1).toString());
  };

  const keyHandler = (e: React.KeyboardEvent) => {
    if (e.code === 'Enter') {
      const trackCount = validateTrackCount();
      if (trackCount) {
        if (trackCount !== module.numTracks) commands.setTrackCount(trackCount);
        editor.restorePreviousEditMode();
      } else {
        setInputTrackCount(module.numTracks.toString());
        void alerting.showInfo(message("invalidTrackCount")).then(() => trackCountInputRef.current?.focus());
      }
      return true;
    }
    if (e.code === 'Escape') {
      editor.restorePreviousEditMode();
      return true;
    }
    return false;
  };

  if (!editingTrackCount) return null;

  return (
    <Modal className="editTrackCount">
      <label htmlFor="trackCount">{message("trackCountLabel")}</label>
      <div className="editTrackCountInput uiArea padded rounded">
        <input
          className="noFocusStyle"
          type="text"
          id="patternLength"
          ref={trackCountInputRef}
          maxLength={3}
          value={inputTrackCount}
          onKeyDown={getSpinnerKeyboardEventHandler(
            incrementTrackCount,
            decrementTrackCount,
            keyHandler,
          )}
          onChange={(e) => setInputTrackCount(e.target.value)}
        />
        <SpinnerButtons
          incrementFn={incrementTrackCount}
          decrementFn={decrementTrackCount}
        />
      </div>
    </Modal>
  );
}
