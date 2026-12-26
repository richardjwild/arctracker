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
import "./SampleEditDialog.css";
import { useStore } from "../../../../store/useStore.ts";
import { hexadecimal } from "../../../../rendering/hexadecimal.ts";
import { commands } from "../../../../control/commands.ts";
import { useEffect, useRef, useState } from "react";
import { alerting } from "../../../../alerting/alert.ts";
import {
  editInstrument,
  emptyInstrument,
  Instrument,
  SampleNameMaxLength,
} from "../../../../editing/editInstrument.ts";
import { message, messageFn } from "../../../../language/messages.ts";
import { notes } from "../../../../rendering/notes.ts";
import { primaryModifier } from "../../../../keyboard/keyBinding.ts";
import { KeyHandler } from "../../../../keyboard/keyHandler.ts";
import FieldLabel from "../../../components/FieldLabel/FieldLabel.tsx";
import { useKeyboardHandler } from "../../../../hooks/useKeyboardHandler.ts";
import {
  SpinnerButtons,
  getSpinnerKeyboardEventHandler,
} from "../../../components/SpinnerButtons/SpinnerButtons.tsx";

type InputState = {
  transpose: string;
  fineTuning: string;
  repeatStart: string;
  repeatEnd: string;
  baseNote: string;
};

const emptyInputState: InputState = {
  transpose: "0",
  fineTuning: "0",
  repeatStart: "0",
  repeatEnd: "0",
  baseNote: "C0",
};

export default function SampleEditDialog() {
  const instrumentIndex = useStore((state) => state.selectedInstrument);
  const instruments = useStore((state) => state.module.instruments);
  const instrumentEditing =
    useStore((state) => state.editorState.editMode) === "instrument";
  const { draftInstrument, setDraftInstrument } = useStore((state) => state);
  const [inputState, setInputState] = useState(emptyInputState);
  const modalRef = useRef<HTMLDivElement>(null);
  const sampleNameRef = useRef<HTMLInputElement>(null);
  const defaultVolumeInputRef = useRef<HTMLInputElement>(null);
  const transposeInputRef = useRef<HTMLInputElement>(null);
  const baseNoteInputRef = useRef<HTMLInputElement>(null);
  const fineTuneInputRef = useRef<HTMLInputElement>(null);
  const sampleRepeatsInputRef = useRef<HTMLInputElement>(null);
  const repeatStartInputRef = useRef<HTMLInputElement>(null);
  const repeatEndInputRef = useRef<HTMLInputElement>(null);
  const loseFocus = () => modalRef.current?.focus();

  const syncInputStateWithDraft = () => {
    setInputState({
      transpose: draftInstrument.transpose.toString(),
      fineTuning: draftInstrument.sample.fineTuning.toString(),
      repeatStart: draftInstrument.repeatStart.toString(),
      repeatEnd: draftInstrument.repeatEnd.toString(),
      baseNote: notes.toString(draftInstrument.sample.baseNote + 1),
    });
  };

  const handleInstrumentEditorInput: KeyHandler = (e) => {
    if (e.code === "Escape") {
      void commands.restoreAndCloseInstrumentEditor();
      return true;
    } else if (e.code === "KeyL" && primaryModifier(e)) {
      void commands.loadSample();
      return true;
    } else if (e.code === "KeyD" && primaryModifier(e)) {
      void commands.deleteSample();
      return true;
    } else if (e.code === "KeyS" && primaryModifier(e)) {
      void commands.saveAndCloseInstrumentEditor();
      return true;
    } else if (e.code === "Digit1" && primaryModifier(e)) {
      sampleNameRef.current?.focus();
      return true;
    } else if (e.code === "Digit2" && primaryModifier(e)) {
      defaultVolumeInputRef.current?.focus();
      return true;
    } else if (e.code === "Digit3" && primaryModifier(e)) {
      transposeInputRef.current?.focus();
      return true;
    } else if (e.code === "Digit4" && primaryModifier(e)) {
      baseNoteInputRef.current?.focus();
      return true;
    } else if (e.code === "Digit5" && primaryModifier(e)) {
      fineTuneInputRef.current?.focus();
      return true;
    } else if (e.code === "Digit6" && primaryModifier(e)) {
      sampleRepeatsInputRef.current?.focus();
      return true;
    } else if (e.code === "Digit7" && primaryModifier(e)) {
      repeatStartInputRef.current?.focus();
      return true;
    } else if (e.code === "Digit8" && primaryModifier(e)) {
      repeatEndInputRef.current?.focus();
      return true;
    }
    return false;
  };

  useKeyboardHandler(handleInstrumentEditorInput, instrumentEditing);

  useEffect(() => {
    if (!instrumentEditing) return;
    const instrument =
      instrumentIndex === null || instrumentIndex >= instruments.length
        ? emptyInstrument()
        : instruments[instrumentIndex];
    setDraftInstrument({ ...instrument, sample: { ...instrument.sample } });
  }, [instruments, instrumentIndex, instrumentEditing]);

  const updateDraftInstrument = (updatedDraftInstrument: Instrument) => {
    setDraftInstrument(updatedDraftInstrument);
  };

  useEffect(() => {
    syncInputStateWithDraft();
    if (instrumentEditing) {
      void editInstrument.auditionInstrument();
    }
  }, [draftInstrument]);

  if (instrumentIndex === null || !instrumentEditing) return null;

  const validateTranspose = () => {
    const transpose = Number(inputState.transpose);
    if (Number.isInteger(transpose) && transpose >= -12 && transpose <= 12) {
      updateDraftInstrument({ ...draftInstrument, transpose });
    } else {
      syncInputStateWithDraft();
      void alerting.showInfo(message("invalidTranspose"));
    }
    loseFocus();
  };

  const incrementTranspose = () => {
    if (draftInstrument.transpose == 12) return;
    updateDraftInstrument({
      ...draftInstrument,
      transpose: draftInstrument.transpose + 1,
    });
  };

  const decrementTranspose = () => {
    if (draftInstrument.transpose == -12) return;
    updateDraftInstrument({
      ...draftInstrument,
      transpose: draftInstrument.transpose - 1,
    });
  };

  const getOctave = (baseNote: string): number | null => {
    const octave = Number(
      baseNote.length === 3 ? baseNote.substring(2) : baseNote.substring(1),
    );
    return octave >= 0 && octave <= 4 ? octave : null;
  };

  const validateBaseNote = () => {
    const baseNote = inputState.baseNote;
    if (baseNote === "") {
      syncInputStateWithDraft();
      void alerting.showInfo(message("baseNoteNotSet"));
      return;
    }
    if (!baseNote.match(/[a-gA-G][#♯]?[0-9]/g)) {
      syncInputStateWithDraft();
      void alerting.showInfo(message("invalidBaseNote"));
      return;
    }
    let octave = getOctave(baseNote);
    if (octave === null) {
      syncInputStateWithDraft();
      void alerting.showInfo(message("invalidBaseNoteOctave"));
      return;
    }
    const note = (
      baseNote.length === 3
        ? baseNote.substring(0, 2)
        : baseNote.substring(0, 1)
    )
      .replace("♯", "#")
      .toUpperCase();
    const recognisedNotes = [
      "C",
      "C#",
      "D",
      "D#",
      "E",
      "F",
      "F#",
      "G",
      "G#",
      "A",
      "A#",
      "B",
    ];
    let relativeNoteIndex = recognisedNotes.indexOf(note);
    if (relativeNoteIndex === -1) {
      if (note === "E#") {
        // E# is enharmonic with F.
        relativeNoteIndex = recognisedNotes.indexOf("F");
      } else if (note === "B#") {
        if (octave === 4) {
          syncInputStateWithDraft();
          void alerting.showInfo(message("invalidBaseNoteOctave"));
          return;
        }
        // B# is enharmonic with C.
        relativeNoteIndex = recognisedNotes.indexOf("C");
        octave += 1;
      } else {
        // This should not happen, but if it does, I would very much like to see what it is.
        syncInputStateWithDraft();
        void alerting.showInfo(messageFn("unrecognisedNote")(note));
        return;
      }
    }
    setDraftInstrument({
      ...draftInstrument,
      sample: {
        ...draftInstrument.sample,
        baseNote: relativeNoteIndex + octave * 12,
      },
    });
  };

  const incrementBaseNote = () => {
    if (draftInstrument.sample.baseNote == notes.allNotes().length - 1) return;
    updateDraftInstrument({
      ...draftInstrument,
      sample: {
        ...draftInstrument.sample,
        baseNote: draftInstrument.sample.baseNote + 1,
      },
    });
  };

  const decrementBaseNote = () => {
    if (draftInstrument.sample.baseNote == 0) return;
    updateDraftInstrument({
      ...draftInstrument,
      sample: {
        ...draftInstrument.sample,
        baseNote: draftInstrument.sample.baseNote - 1,
      },
    });
  };

  const validateFineTune = () => {
    const fineTune = Number(inputState.fineTuning);
    if (Number.isInteger(fineTune) && fineTune >= -128 && fineTune <= 127) {
      updateDraftInstrument({
        ...draftInstrument,
        sample: {
          ...draftInstrument.sample,
          fineTuning: fineTune,
        },
      });
    } else {
      syncInputStateWithDraft();
      void alerting.showInfo(message("invalidFineTune"));
    }
  };

  const incrementFineTune = () => {
    if (draftInstrument.sample.fineTuning == 127) return;
    updateDraftInstrument({
      ...draftInstrument,
      sample: {
        ...draftInstrument.sample,
        fineTuning: draftInstrument.sample.fineTuning + 1,
      },
    });
  };

  const decrementFineTune = () => {
    if (draftInstrument.sample.fineTuning == -128) return;
    updateDraftInstrument({
      ...draftInstrument,
      sample: {
        ...draftInstrument.sample,
        fineTuning: draftInstrument.sample.fineTuning - 1,
      },
    });
  };

  const setSampleRepeats = () => {
    const repeatEnd =
      draftInstrument.repeatEnd <= 0
        ? draftInstrument.sample.sampleLength - 1
        : draftInstrument.repeatEnd;
    updateDraftInstrument({
      ...draftInstrument,
      repeats: true,
      repeatEnd,
    });
  };

  const setSampleNoRepeat = () => {
    updateDraftInstrument({
      ...draftInstrument,
      repeats: false,
    });
  };

  const updateRepeatStart = () => {
    const repeatStart = Number(inputState.repeatStart);
    if (
      Number.isInteger(repeatStart) &&
      repeatStart >= 0 &&
      repeatStart <= draftInstrument.repeatEnd - 1
    ) {
      updateDraftInstrument({
        ...draftInstrument,
        repeatStart,
      });
    } else {
      syncInputStateWithDraft();
      void alerting.showInfo(message("invalidRepeatStart"));
    }
    loseFocus();
  };

  const incrementRepeatStart = () => {
    if (draftInstrument.repeatStart >= draftInstrument.repeatEnd - 1) return;
    setDraftInstrument({
      ...draftInstrument,
      repeatStart: draftInstrument.repeatStart + 1,
    });
  };

  const decrementRepeatStart = () => {
    if (draftInstrument.repeatStart <= 0) return;
    setDraftInstrument({
      ...draftInstrument,
      repeatStart: draftInstrument.repeatStart - 1,
    });
  };

  const updateRepeatEnd = () => {
    const repeatEnd = Number(inputState.repeatEnd);
    if (
      Number.isInteger(repeatEnd) &&
      repeatEnd > draftInstrument.repeatStart &&
      repeatEnd <= draftInstrument.sample.sampleLength - 1
    ) {
      updateDraftInstrument({
        ...draftInstrument,
        repeatEnd,
      });
    } else {
      syncInputStateWithDraft();
      void alerting.showInfo(message("invalidRepeatEnd"));
    }
    loseFocus();
  };

  const incrementRepeatEnd = () => {
    if (draftInstrument.repeatEnd >= draftInstrument.sample.sampleLength - 1) return;
    setDraftInstrument({
      ...draftInstrument,
      repeatEnd: draftInstrument.repeatEnd + 1,
    });
  };

  const decrementRepeatEnd = () => {
    if (draftInstrument.repeatEnd <= draftInstrument.repeatStart + 1) return;
    setDraftInstrument({
      ...draftInstrument,
      repeatEnd: draftInstrument.repeatEnd - 1,
    });
  };

  return (
    <Modal ref={modalRef} className="sampleEdit">
      <h1 className="instrumentEditTitle padded">
        {messageFn("instrumentTitle")(
          hexadecimal.toHex(instrumentIndex + 1, 2),
        )}
      </h1>
      <FieldLabel
        text={message("instrumentNameLabel")}
        className="sampleNameLabel"
        associatedField="sampleNameInput"
        hotkey={1}
      />
      <div className="sampleNameEdit uiArea padded rounded sampleEditField">
        <input
          type="text"
          id="sampleNameInput"
          maxLength={SampleNameMaxLength}
          value={draftInstrument.name}
          onChange={(e) => {
            updateDraftInstrument({ ...draftInstrument, name: e.target.value });
          }}
          ref={sampleNameRef}
        />
      </div>
      <FieldLabel
        text={message("instrumentDefaultVolumeLabel")}
        className="defaultVolumeLabel"
        associatedField="defaultVolumeInput"
        hotkey={2}
      />
      <div className="defaultVolumeEdit uiArea padded rounded sampleEditField">
        <input
          type="range"
          id="defaultVolumeInput"
          min={0}
          max={255}
          value={draftInstrument.defaultVolume}
          onChange={(e) => {
            updateDraftInstrument({
              ...draftInstrument,
              defaultVolume: e.target.valueAsNumber,
            });
          }}
          ref={defaultVolumeInputRef}
        />
        <span className="rangeValue">
          {Math.round((100 * draftInstrument.defaultVolume) / 255) + "%"}
        </span>
      </div>
      <FieldLabel
        text={message("instrumentTransposeLabel")}
        className="transposeLabel"
        associatedField="transposeInput"
        hotkey={3}
      />
      <div className="transposeEdit uiArea padded rounded sampleEditField">
        <input
          type="text"
          id="transposeInput"
          value={inputState.transpose}
          onChange={(e) =>
            setInputState({
              ...inputState,
              transpose: e.target.value,
            })
          }
          onBlur={(e) => {
            e.preventDefault();
            validateTranspose();
          }}
          onKeyDown={getSpinnerKeyboardEventHandler(
            incrementTranspose,
            decrementTranspose,
          )}
          ref={transposeInputRef}
        />
        <SpinnerButtons
          incrementFn={incrementTranspose}
          decrementFn={decrementTranspose}
        />
      </div>
      {draftInstrument.sample.sampleLength > 0 && (
        <>
          <FieldLabel
            text={message("instrumentSampleLengthLabel")}
            className="sampleLengthLabel"
          />
          <div className="sampleLengthEdit padded sampleEditField">
            <input
              type="text"
              className="readonly"
              readOnly
              value={draftInstrument.sample.sampleLength}
            />
          </div>
          <FieldLabel
            text={message("sampleRateLabel")}
            className="sampleRateLabel"
          />
          <div className="sampleRateEdit padded sampleEditField">
            <input
              type="text"
              className="readonly"
              readOnly
              value={
                draftInstrument.sample.sampleRate === 0
                  ? ""
                  : `${draftInstrument.sample.sampleRate}Hz`
              }
            />
          </div>
          <FieldLabel
            text={message("instrumentBaseNoteLabel")}
            className="baseNoteLabel"
            associatedField="baseNoteInput"
            hotkey={4}
          />
          <div className="baseNoteEdit uiArea padded rounded sampleEditField">
            <input
              type="text"
              id="baseNoteInput"
              value={inputState.baseNote}
              maxLength={3}
              onChange={(e) =>
                setInputState({
                  ...inputState,
                  baseNote: e.target.value,
                })
              }
              onBlur={(e) => {
                e.preventDefault();
                validateBaseNote();
                loseFocus();
              }}
              onKeyDown={getSpinnerKeyboardEventHandler(
                incrementBaseNote,
                decrementBaseNote,
              )}
              ref={baseNoteInputRef}
            />
            <SpinnerButtons
              incrementFn={incrementBaseNote}
              decrementFn={decrementBaseNote}
            />
          </div>
          <FieldLabel
            text={message("instrumentFineTuneLabel")}
            className="fineTuneLabel"
            associatedField="fineTuneInput"
            hotkey={5}
          />
          <div className="fineTuneEdit uiArea padded rounded sampleEditField">
            <input
              type="text"
              id="fineTuneInput"
              value={inputState.fineTuning}
              maxLength={3}
              onChange={(e) =>
                setInputState({
                  ...inputState,
                  fineTuning: e.target.value,
                })
              }
              onBlur={(e) => {
                e.preventDefault();
                validateFineTune();
              }}
              onKeyDown={getSpinnerKeyboardEventHandler(
                incrementFineTune,
                decrementFineTune,
              )}
              ref={fineTuneInputRef}
            />
            <SpinnerButtons
              incrementFn={incrementFineTune}
              decrementFn={decrementFineTune}
            />
          </div>
          <FieldLabel
            text={message("instrumentSampleLoopsLabel")}
            className="sampleRepeatsLabel"
            associatedField={
              draftInstrument.repeats ? "sampleRepeatsYes" : "sampleRepeatsNo"
            }
            hotkey={6}
          />
          <div className="sampleRepeatsEdit padded sampleEditField radio">
            <input
              type="radio"
              id="sampleRepeatsYes"
              name="sampleRepeats"
              checked={draftInstrument.repeats}
              onChange={setSampleRepeats}
              ref={draftInstrument.repeats ? sampleRepeatsInputRef : null}
            />
            <label htmlFor="sampleRepeatsYes">{message("yes")}</label>
            <input
              type="radio"
              id="sampleRepeatsNo"
              name="sampleRepeats"
              checked={!draftInstrument.repeats}
              onChange={setSampleNoRepeat}
              ref={draftInstrument.repeats ? null : sampleRepeatsInputRef}
            />
            <label htmlFor="sampleRepeatsNo">{message("no")}</label>
          </div>
        </>
      )}
      {draftInstrument.repeats && (
        <>
          <FieldLabel
            text={message("instrumentLoopStartLabel")}
            className="repeatStartLabel"
            associatedField="repeatStartInput"
            hotkey={7}
          />
          <div className="repeatStartEdit uiArea padded rounded sampleEditField">
            <input
              type="text"
              id="repeatStartInput"
              value={inputState.repeatStart}
              onChange={(e) =>
                setInputState({
                  ...inputState,
                  repeatStart: e.target.value,
                })
              }
              onBlur={(e) => {
                e.preventDefault();
                updateRepeatStart();
              }}
              onKeyDown={getSpinnerKeyboardEventHandler(
                incrementRepeatStart,
                decrementRepeatStart,
              )}
              ref={repeatStartInputRef}
            />
            <SpinnerButtons
              incrementFn={incrementRepeatStart}
              decrementFn={decrementRepeatStart}
            />
          </div>
          <FieldLabel
            text={message("instrumentLoopEndLabel")}
            className="repeatEndLabel"
            associatedField="repeatEndInput"
            hotkey={8}
          />
          <div className="repeatEndEdit uiArea padded rounded sampleEditField">
            <input
              type="text"
              id="repeatEndInput"
              value={inputState.repeatEnd}
              onChange={(e) =>
                setInputState({
                  ...inputState,
                  repeatEnd: e.target.value,
                })
              }
              onBlur={(e) => {
                e.preventDefault();
                updateRepeatEnd();
              }}
              onKeyDown={getSpinnerKeyboardEventHandler(
                incrementRepeatEnd,
                decrementRepeatEnd,
              )}
              ref={repeatEndInputRef}
            />
            <SpinnerButtons
              incrementFn={incrementRepeatEnd}
              decrementFn={decrementRepeatEnd}
            />
          </div>
        </>
      )}
      <div className="saveCloseButtons">
        <button type="button" onClick={commands.loadSample}>
          {message("loadSampleButtonLabel")}
        </button>
        <button type="button" onClick={commands.deleteSample}>
          {message("deleteSampleButtonLabel")}
        </button>
        <button type="button" onClick={commands.exportSample}>
          {message("exportSampleButtonLabel")}
        </button>
        <button type="button" onClick={commands.saveAndCloseInstrumentEditor}>
          {message("saveButtonLabel")}
        </button>
        <button
          type="button"
          onClick={commands.restoreAndCloseInstrumentEditor}
        >
          {message("cancelButtonLabel")}
        </button>
      </div>
    </Modal>
  );
}
