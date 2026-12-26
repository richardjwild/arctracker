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
import { message } from "../../../../language/messages.ts";
import "./EditAppConfig.css";
import { useStore } from "../../../../store/useStore.ts";
import { audioDevice, AudioDeviceInfo } from "../../../../audioDevice/audioDevice.ts";
import { useEffect, useRef, useState } from "react";
import {
  AppConfig,
  appConfig, DraftAppConfig,
  SelectedAudioDevice, SelectedSampleRate
} from "../../../../config/appConfig.ts";
import { alerting } from "../../../../alerting/alert.ts";
import { midi, MidiDeviceInfo } from "../../../../midi/midi.ts";
import FieldLabel from "../../../components/FieldLabel/FieldLabel.tsx";
import { primaryModifier } from "../../../../keyboard/keyBinding.ts";
import { KeyHandler } from "../../../../keyboard/keyHandler.ts";
import { useKeyboardHandler } from "../../../../hooks/useKeyboardHandler.ts";
import { getSpinnerKeyboardEventHandler, SpinnerButtons } from "../../../components/SpinnerButtons/SpinnerButtons.tsx";
import { MaxPatternLength } from "../../../../editing/pattern.ts";
import { MaxTrackCount } from "../../../../module/module.ts";
import { MaxBeatsPerMinute, MaxLinesPerBeat, MinBeatsPerMinute } from "../../../../editing/tempo.ts";
import { error } from "@tauri-apps/plugin-log";

const defaultOutputDeviceIndex = -1;
const defaultConfig: DraftAppConfig = {
  selectedAudioDevice: "default",
  selectedSampleRate: "auto",
  selectedMidiDevice: null,
  defaultAuthorName: null,
  defaultPatternLength: 64,
  defaultTrackCount: 8,
  defaultLinesPerBeat: 4,
  defaultBeatsPerMinute: 120,
};

function deviceSelected(
  outputDevice: AudioDeviceInfo,
  selectedDevice: SelectedAudioDevice | undefined,
) {
  if (!selectedDevice) return false;
  if (selectedDevice === "default") {
    return outputDevice.deviceIndex === defaultOutputDeviceIndex;
  }
  return (
    selectedDevice.name === outputDevice.name &&
    selectedDevice.hostApiName === outputDevice.hostApiName
  );
}

function getDeviceIndex(device: AudioDeviceInfo | "default") {
  return device === "default" ? defaultOutputDeviceIndex : device.deviceIndex;
}

export default function EditAppConfig() {
  const editMode = useStore((state) => state.editorState.editMode);
  const editing = editMode === "appConfig";
  const draftAppConfig = useStore((state) => state).draftAppConfig || defaultConfig;
  const setDraftAppConfig = useStore((state) => state.setDraftAppConfig);
  const [inputPatternLength, setInputPatternLength] = useState("");
  const [inputTrackCount, setInputTrackCount] = useState("");
  const [inputLinesPerBeat, setInputLinesPerBeat] = useState("");
  const [inputBeatsPerMinute, setInputBeatsPerMinute] = useState("");
  const [availableOutputs, setAvailableOutputs] = useState<AudioDeviceInfo[]>(
    [],
  );
  const [availableMidiInputs, setAvailableMidiInputs] = useState<
    MidiDeviceInfo[]
  >([]);
  const outputDeviceSelectRef = useRef<HTMLSelectElement>(null);
  const outputSampleRateRef = useRef<HTMLInputElement>(null);
  const midiInputDeviceSelectRef = useRef<HTMLSelectElement>(null);
  const defaultAuthorNameInputRef = useRef<HTMLInputElement>(null);
  const defaultPatternLengthInputRef = useRef<HTMLInputElement>(null);
  const defaultTrackCountInputRef = useRef<HTMLInputElement>(null);
  const defaultLinesPerBeatInputRef = useRef<HTMLInputElement>(null);
  const defaultBeatsPerMinuteInputRef = useRef<HTMLInputElement>(null);

  const keyHandler: KeyHandler = (e) => {
    if (e.code === "Escape") {
      appConfig.hideDialog();
      return true;
    } else if (e.code === "KeyS" && primaryModifier(e)) {
      void appConfig.update();
      return true;
    } else if (e.code === "Digit1" && primaryModifier(e)) {
      outputDeviceSelectRef.current?.focus();
      return true;
    } else if (e.code === "Digit2" && primaryModifier(e)) {
      outputSampleRateRef.current?.focus();
      return true;
    } else if (e.code === "Digit3" && primaryModifier(e)) {
      midiInputDeviceSelectRef.current?.focus();
      return true;
    } else if (e.code === "Digit4" && primaryModifier(e)) {
      defaultAuthorNameInputRef.current?.focus();
      return true;
    } else if (e.code === "Digit5" && primaryModifier(e)) {
      defaultPatternLengthInputRef.current?.focus();
      return true;
    } else if (e.code === "Digit6" && primaryModifier(e)) {
      defaultTrackCountInputRef.current?.focus();
      return true;
    } else if (e.code === "Digit7" && primaryModifier(e)) {
      defaultLinesPerBeatInputRef.current?.focus();
      return true;
    } else if (e.code === "Digit8" && primaryModifier(e)) {
      defaultBeatsPerMinuteInputRef.current?.focus();
      return true;
    }
    return false;
  };

  useKeyboardHandler(keyHandler, editing);

  const syncDraftConfigWithCurrent = async (currentConfig: AppConfig) => {
    try {
      const audioOutputs = await audioDevice.getAvailableOutputs();
      const midiInputs = await midi.getAvailableInputs();
      setAvailableOutputs(audioOutputs);
      setAvailableMidiInputs(midiInputs);
      const selectedAudioDevice =
        currentConfig.selectedAudioDevice === "default"
          ? "default"
          : (audioOutputs.find((output) =>
              deviceSelected(output, currentConfig.selectedAudioDevice),
            ) ?? "default");
      const selectedMidiDevice =
        currentConfig.selectedMidiDevice === null
          ? null
          : (midiInputs.find(
              (input) => input.name === currentConfig.selectedMidiDevice?.name,
            ) ?? null);
      setDraftAppConfig({
        selectedAudioDevice,
        selectedSampleRate: currentConfig.selectedSampleRate || "auto",
        selectedMidiDevice,
        defaultAuthorName: currentConfig.defaultAuthorName,
        defaultPatternLength: currentConfig.defaultPatternLength,
        defaultTrackCount: currentConfig.defaultTrackCount,
        defaultLinesPerBeat: currentConfig.defaultLinesPerBeat,
        defaultBeatsPerMinute: currentConfig.defaultBeatsPerMinute,
      });
      setInputPatternLength(currentConfig.defaultPatternLength.toString());
      setInputTrackCount(currentConfig.defaultTrackCount.toString());
      setInputLinesPerBeat(currentConfig.defaultLinesPerBeat.toString());
      setInputBeatsPerMinute(currentConfig.defaultBeatsPerMinute.toString());
    } catch (e) {
      void error(e as string);
    }
  };

  useEffect(() => {
    if (!editing) return;
    const currentConfig = appConfig.get();
    void syncDraftConfigWithCurrent(currentConfig);
  }, [editing]);

  if (!editing) return null;

  const setSelectedAudioDevice = (deviceIndex: number) => {
    if (deviceIndex === defaultOutputDeviceIndex) {
      setDraftAppConfig({
        ...draftAppConfig,
        selectedAudioDevice: "default",
      });
      return;
    }
    const selectedOutput = availableOutputs.find(
      (output) => output.deviceIndex === deviceIndex,
    );
    if (selectedOutput) {
      setDraftAppConfig({
        ...draftAppConfig,
        selectedAudioDevice: selectedOutput,
      });
    }
  };

  const setSelectedSampleRate = (selectedSampleRate: SelectedSampleRate) => {
    setDraftAppConfig({
      ...draftAppConfig,
      selectedSampleRate,
    })
  };

  const setSelectedMidiDevice = (deviceName: string) => {
    if (deviceName === "")
      setDraftAppConfig({
        ...draftAppConfig,
        selectedMidiDevice: null,
      });
    else
      setDraftAppConfig({
        ...draftAppConfig,
        selectedMidiDevice: { name: deviceName },
      });
  };

  const validateDefaultPatternLength = (): boolean => {
    const patternLength = Number(inputPatternLength);
    if (
      Number.isInteger(patternLength) &&
      patternLength >= 1 &&
      patternLength <= 1000
    ) {
      setDraftAppConfig({
        ...draftAppConfig,
        defaultPatternLength: patternLength,
      })
      return true;
    } else {
      void alerting.showInfo(message("invalidDefaultPatternLength"));
      setInputPatternLength(draftAppConfig.defaultPatternLength.toString());
      return false;
    }
  };

  const incrementDefaultPatternLength = () => {
    let defaultPatternLength = draftAppConfig.defaultPatternLength;
    if (defaultPatternLength === MaxPatternLength) return;
    defaultPatternLength += 1;
    setDraftAppConfig({
      ...draftAppConfig,
      defaultPatternLength,
    })
    setInputPatternLength(defaultPatternLength.toString());
  };

  const decrementDefaultPatternLength = () => {
    let defaultPatternLength = draftAppConfig.defaultPatternLength;
    if (defaultPatternLength === 1) return;
    defaultPatternLength -= 1;
    setDraftAppConfig({
      ...draftAppConfig,
      defaultPatternLength,
    })
    setInputPatternLength(defaultPatternLength.toString());
  };

  const validateDefaultTrackCount = (): boolean => {
    const trackCount = Number(inputTrackCount);
    if (
      Number.isInteger(trackCount) &&
      trackCount >= 1 &&
      trackCount <= 256
    ) {
      setDraftAppConfig({
        ...draftAppConfig,
        defaultTrackCount: trackCount,
      })
      return true;
    } else {
      void alerting.showInfo(message("invalidTrackCount"));
      setInputTrackCount(draftAppConfig.defaultTrackCount.toString());
      return false;
    }
  };

  const incrementDefaultTrackCount = () => {
    let defaultTrackCount = draftAppConfig.defaultTrackCount;
    if (defaultTrackCount === MaxTrackCount) return;
    defaultTrackCount += 1;
    setDraftAppConfig({
      ...draftAppConfig,
      defaultTrackCount,
    })
    setInputTrackCount(defaultTrackCount.toString());
  };

  const decrementDefaultTrackCount = () => {
    let defaultTrackCount = draftAppConfig.defaultTrackCount;
    if (defaultTrackCount === 1) return;
    defaultTrackCount -= 1;
    setDraftAppConfig({
      ...draftAppConfig,
      defaultTrackCount,
    })
    setInputTrackCount(defaultTrackCount.toString());
  };

  const validateDefaultLinesPerBeat = (): boolean => {
    const linesPerBeat = Number(inputLinesPerBeat);
    if (
      Number.isInteger(linesPerBeat) &&
      linesPerBeat >= 1 &&
      linesPerBeat <= MaxLinesPerBeat
    ) {
      setDraftAppConfig({
        ...draftAppConfig,
        defaultLinesPerBeat: linesPerBeat,
      })
      return true;
    } else {
      void alerting.showInfo(message("invalidLinesPerBeat"));
      setInputLinesPerBeat(draftAppConfig.defaultLinesPerBeat.toString());
      return false;
    }
  };

  const incrementDefaultLinesPerBeat = () => {
    let defaultLinesPerBeat = draftAppConfig.defaultLinesPerBeat;
    if (defaultLinesPerBeat === MaxLinesPerBeat) return;
    defaultLinesPerBeat += 1;
    setDraftAppConfig({
      ...draftAppConfig,
      defaultLinesPerBeat,
    });
    setInputLinesPerBeat(defaultLinesPerBeat.toString());
  };

  const decrementDefaultLinesPerBeat = () => {
    let defaultLinesPerBeat = draftAppConfig.defaultLinesPerBeat;
    if (defaultLinesPerBeat === 1) return;
    defaultLinesPerBeat -= 1;
    setDraftAppConfig({
      ...draftAppConfig,
      defaultLinesPerBeat,
    });
    setInputLinesPerBeat(defaultLinesPerBeat.toString());
  };

  const validateDefaultBeatsPerMinute = (): boolean => {
    const beatsPerMinute = Number(inputBeatsPerMinute);
    if (
      Number.isInteger(beatsPerMinute) &&
      beatsPerMinute >= MinBeatsPerMinute &&
      beatsPerMinute <= MaxBeatsPerMinute
    ) {
      setDraftAppConfig({
        ...draftAppConfig,
        defaultBeatsPerMinute: beatsPerMinute,
      })
      return true;
    } else {
      void alerting.showInfo(message("invalidTempo"));
      setInputBeatsPerMinute(draftAppConfig.defaultBeatsPerMinute.toString());
      return false;
    }
  };

  const incrementDefaultBeatsPerMinute = () => {
    let defaultBeatsPerMinute = draftAppConfig.defaultBeatsPerMinute;
    if (defaultBeatsPerMinute === MaxBeatsPerMinute) return;
    defaultBeatsPerMinute += 1;
    setDraftAppConfig({
      ...draftAppConfig,
      defaultBeatsPerMinute,
    });
    setInputBeatsPerMinute(defaultBeatsPerMinute.toString());
  };

  const decrementDefaultBeatsPerMinute = () => {
    let defaultBeatsPerMinute = draftAppConfig.defaultBeatsPerMinute;
    if (defaultBeatsPerMinute === MinBeatsPerMinute) return;
    defaultBeatsPerMinute -= 1;
    setDraftAppConfig({
      ...draftAppConfig,
      defaultBeatsPerMinute,
    });
    setInputBeatsPerMinute(defaultBeatsPerMinute.toString());
  };

  return (
    <Modal className="editAppConfig">
      <FieldLabel
        className="outputDeviceLabel"
        associatedField="outputDeviceSelect"
        hotkey={1}
        text={message("outputDeviceLabel")}
      />
      <div className="outputDeviceEdit uiArea padded rounded">
        <div className="select-wrapper">
          <select
            id="outputDeviceSelect"
            name="outputDevice"
            onChange={(e) => setSelectedAudioDevice(Number(e.target.value))}
            value={getDeviceIndex(draftAppConfig.selectedAudioDevice)}
            ref={outputDeviceSelectRef}
          >
            <option value={defaultOutputDeviceIndex}>
              {message("defaultOutputDevice")}
            </option>
            {availableOutputs.toSorted(
              (a: AudioDeviceInfo, b: AudioDeviceInfo) =>
                a.hostApiName.localeCompare(b.hostApiName) ||
                a.name.localeCompare(b.name)).map((output: AudioDeviceInfo) => (
              <option key={output.deviceIndex} value={output.deviceIndex}>
                {`${output.name} (${output.hostApiName})`}
              </option>
            ))}
          </select>
        </div>
      </div>
      <FieldLabel
        className="outputSampleRateLabel"
        associatedField="outputSampleRateInput"
        hotkey={2}
        text={message("outputSampleRateLabel")}
      />
      <div className="outputSampleRateEdit radio">
        <input
          type="radio"
          id="outputSampleRateAuto"
          name="outputSampleRate"
          checked={draftAppConfig.selectedSampleRate === "auto"}
          onChange={() => setSelectedSampleRate("auto")}
          ref={draftAppConfig.selectedSampleRate === "auto" ? outputSampleRateRef : null}
        />
        <label htmlFor="outputSampleRateAuto">{message("sampleRateAuto")}</label>
        <input
          type="radio"
          id="outputSampleRate44"
          name="outputSampleRate"
          checked={draftAppConfig.selectedSampleRate === 44100}
          onChange={() => setSelectedSampleRate(44100)}
          ref={draftAppConfig.selectedSampleRate === 44100 ? outputSampleRateRef : null}
        />
        <label htmlFor="outputSampleRate44">{message("sampleRate44")}</label>
        <input
          type="radio"
          id="outputSampleRate48"
          name="outputSampleRate"
          checked={draftAppConfig.selectedSampleRate === 48000}
          onChange={() => setSelectedSampleRate(48000)}
          ref={draftAppConfig.selectedSampleRate === 48000 ? outputSampleRateRef : null}
        />
        <label htmlFor="outputSampleRate48">{message("sampleRate48")}</label>
        <input
          type="radio"
          id="outputSampleRate88"
          name="outputSampleRate"
          checked={draftAppConfig.selectedSampleRate === 88200}
          onChange={() => setSelectedSampleRate(88200)}
          ref={draftAppConfig.selectedSampleRate === 88200 ? outputSampleRateRef : null}
        />
        <label htmlFor="outputSampleRate88">{message("sampleRate88")}</label>
        <input
          type="radio"
          id="outputSampleRate96"
          name="outputSampleRate"
          checked={draftAppConfig.selectedSampleRate === 96000}
          onChange={() => setSelectedSampleRate(96000)}
          ref={draftAppConfig.selectedSampleRate === 96000 ? outputSampleRateRef : null}
        />
        <label htmlFor="outputSampleRate96">{message("sampleRate96")}</label>
      </div>
      <FieldLabel
        className="midiInputDeviceLabel"
        associatedField="midiInputDeviceSelect"
        hotkey={3}
        text={message("midiInputDeviceLabel")}
        />
      <div className="midiInputDeviceEdit uiArea padded rounded">
        <div className="select-wrapper">
          <select
            id="midiInputDeviceSelect"
            name="midiInputDevice"
            onChange={(e) => setSelectedMidiDevice(e.target.value)}
            value={draftAppConfig.selectedMidiDevice?.name || ""}
            ref={midiInputDeviceSelectRef}
          >
            <option value={""}>{message("noMidiInputDevice")}</option>
            {availableMidiInputs.map((input, i) => (
              <option key={i} value={input.name}>
                {input.name}
              </option>
            ))}
          </select>
        </div>
      </div>
      <FieldLabel
        className="defaultAuthorNameLabel"
        associatedField="defaultAuthorNameInput"
        hotkey={4}
        text={message("defaultAuthorNameLabel")}
      />
      <div className="defaultAuthorNameEdit uiArea padded rounded">
        <input
          type="text"
          id="defaultAuthorNameInput"
          maxLength={65}
          value={draftAppConfig.defaultAuthorName || ""}
          onChange={(e) =>
            setDraftAppConfig({
              ...draftAppConfig,
              defaultAuthorName: e.target.value,
            })
          }
          ref={defaultAuthorNameInputRef}
        />
      </div>
      <FieldLabel
        className="defaultPatternLengthLabel"
        associatedField="defaultPatternLengthInput"
        hotkey={5}
        text={message("defaultPatternLengthLabel")}
      />
      <div className="defaultPatternLengthEdit uiArea padded rounded">
        <input
          type="text"
          id="defaultPatternLengthInput"
          maxLength={4}
          value={inputPatternLength}
          onChange={(e) => setInputPatternLength(e.target.value)}
          onBlur={validateDefaultPatternLength}
          onKeyDown={getSpinnerKeyboardEventHandler(
            incrementDefaultPatternLength,
            decrementDefaultPatternLength,
          )}
          ref={defaultPatternLengthInputRef}
        />
        <SpinnerButtons
          incrementFn={incrementDefaultPatternLength}
          decrementFn={decrementDefaultPatternLength}
        />
      </div>
      <FieldLabel
        className="defaultTrackCountLabel"
        associatedField="defaultTrackCountInput"
        hotkey={6}
        text={message("defaultTrackCountLabel")}
      />
      <div className="defaultTrackCountEdit uiArea padded rounded">
        <input
          type="text"
          id="defaultTrackCountInput"
          maxLength={3}
          value={inputTrackCount}
          onChange={(e) => setInputTrackCount(e.target.value)}
          onBlur={validateDefaultTrackCount}
          onKeyDown={getSpinnerKeyboardEventHandler(
            incrementDefaultTrackCount,
            decrementDefaultTrackCount,
          )}
          ref={defaultTrackCountInputRef}
        />
        <SpinnerButtons
          incrementFn={incrementDefaultTrackCount}
          decrementFn={decrementDefaultTrackCount}
        />
      </div>
      <FieldLabel
        className="defaultLinesPerBeatLabel"
        associatedField="defaultLinesPerBeatInput"
        hotkey={7}
        text={message("defaultLinesPerBeatLabel")}
      />
      <div className="defaultLinesPerBeatEdit uiArea padded rounded">
        <input
          type="text"
          id="defaultLinesPerBeatInput"
          maxLength={3}
          value={inputLinesPerBeat}
          onChange={(e) => setInputLinesPerBeat(e.target.value)}
          onBlur={validateDefaultLinesPerBeat}
          onKeyDown={getSpinnerKeyboardEventHandler(
            incrementDefaultLinesPerBeat,
            decrementDefaultLinesPerBeat,
          )}
          ref={defaultLinesPerBeatInputRef}
        />
        <SpinnerButtons
          incrementFn={incrementDefaultLinesPerBeat}
          decrementFn={decrementDefaultLinesPerBeat}
        />
      </div>
      <FieldLabel
        className="defaultBeatsPerMinuteLabel"
        associatedField="defaultBeatsPerMinuteInput"
        hotkey={8}
        text={message("defaultBeatsPerMinuteLabel")}
      />
      <div className="defaultBeatsPerMinuteEdit uiArea padded rounded">
        <input
          type="text"
          id="defaultBeatsPerMinuteInput"
          maxLength={3}
          value={inputBeatsPerMinute}
          onChange={(e) => setInputBeatsPerMinute(e.target.value)}
          onBlur={validateDefaultBeatsPerMinute}
          onKeyDown={getSpinnerKeyboardEventHandler(
            incrementDefaultBeatsPerMinute,
            decrementDefaultBeatsPerMinute,
          )}
          ref={defaultBeatsPerMinuteInputRef}
        />
        <SpinnerButtons
          incrementFn={incrementDefaultBeatsPerMinute}
          decrementFn={decrementDefaultBeatsPerMinute}
        />
      </div>
      <div className="saveCloseButtons">
        <button type="button" onClick={appConfig.update}>
          {message("saveButtonLabel")}
        </button>
        <button type="button" onClick={appConfig.hideDialog}>
          {message("cancelButtonLabel")}
        </button>
      </div>
    </Modal>
  );
}
