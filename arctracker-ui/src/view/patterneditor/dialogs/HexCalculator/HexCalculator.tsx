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

import "./HexCalculator.css";
import { message } from "../../../../language/messages.ts";
import { useStore } from "../../../../store/useStore.ts";
import Modal from "../../../components/Modal/Modal.tsx";
import { useEffect, useRef, useState } from "react";
import { commands } from "../../../../control/commands.ts";
import { hexadecimal } from "../../../../rendering/hexadecimal.ts";
import { KeyHandler } from "../../../../keyboard/keyHandler.ts";
import FieldLabel from "../../../components/FieldLabel/FieldLabel.tsx";
import { primaryModifier } from "../../../../keyboard/keyBinding.ts";
import { useKeyboardHandler } from "../../../../hooks/useKeyboardHandler.ts";

export default function HexCalculator() {
  const calculatorActive = useStore((state) => state.hexCalculatorActive);
  const [decimalValue, setDecimalValue] = useState("");
  const [hexValue, setHexValue] = useState("");
  const decimalValueInputRef = useRef<HTMLInputElement>(null);
  const hexValueInputRef = useRef<HTMLInputElement>(null);

  const handleKeys: KeyHandler = (e) => {
    if (e.code === 'Escape') {
      commands.closeHexCalculator();
      return true;
    } else if (e.code === 'Digit1' && primaryModifier(e)) {
      decimalValueInputRef.current?.focus();
      return true;
    } else if (e.code === 'Digit2' && primaryModifier(e)) {
      hexValueInputRef.current?.focus();
      return true;
    }
    return false;
  };

  useKeyboardHandler(handleKeys, calculatorActive);

  useEffect(() => {
    if (!calculatorActive) return;
    setDecimalValue("");
    setHexValue("");
  }, [calculatorActive])

  const calculateHexValue = () => {
    const decimal = Number(decimalValue);
    if (!Number.isInteger(decimal) || decimal < 0 || decimal > 255) {
      setHexValue("!!");
      return;
    }
    setHexValue(hexadecimal.toHex(decimal, 2));
  };

  const calculateDecimalValue = () => {
    const hex = hexadecimal.fromHex(hexValue);
    if (hex === null) {
      setDecimalValue("!!!");
    } else {
      setDecimalValue(hex.toString());
      setHexValue(hexValue.toUpperCase());
    }
  };

  const HexCalculator = (
    <Modal className="hexCalculator">
      <FieldLabel
        className="decimalValueLabel"
        associatedField="decimalValueInput"
        text={message("decimalValueLabel")}
        hotkey={1}
      />
      <div className="decimalValueEdit uiArea padded rounded">
        <input
          type="text"
          id="decimalValueInput"
          maxLength={3}
          value={decimalValue}
          onBlur={calculateHexValue}
          onChange={(e) => setDecimalValue(e.target.value)}
          ref={decimalValueInputRef}
        />
      </div>
      <FieldLabel
        className="hexValueLabel"
        associatedField="hexValueInput"
        text={message("hexValueLabel")}
        hotkey={2}
      />
      <div className="hexValueEdit uiArea padded rounded">
        <input
          type="text"
          id="hexValueInput"
          maxLength={2}
          value={hexValue}
          onBlur={calculateDecimalValue}
          onChange={(e) => setHexValue(e.target.value)}
          ref={hexValueInputRef}
        />
      </div>
    </Modal>
  );

  return (
    <>
      {calculatorActive && HexCalculator}
      <div className="hexCalculatorArea">
        <button
          type="button"
          className="left right"
          title={message("hexCalculatorButtonTooltip")}
          onClick={commands.openHexCalculator}
        >
          Hex
        </button>
      </div>
    </>
  );
}
