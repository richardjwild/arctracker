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
import React, { useEffect, useRef, useState } from "react";
import { engine } from "../../../../engine/engine.ts";
import "./Sequence.css";
import useSyncSequenceWithTransport from "../../../../hooks/useSyncSequenceWithTransport.ts";
import { commands } from "../../../../control/commands.ts";
import useSequencePosition from "../../../../hooks/useSequencePosition.ts";
import { message, messageFn } from "../../../../language/messages.ts";

export default function Sequence() {
  const moduleId = useStore((state) => state.moduleId);
  const tuneLength = useStore((state) => state.module.tuneLength);
  const moduleSequence = useStore((state) => state.sequence);
  const playing = useStore((state) => state.transportState.playing);
  const numPatterns = useStore((state) => state.module.numPatterns);
  const { sequencePos } = useSequencePosition();

  const digits = Math.max(2, String(numPatterns - 1).length);
  const containerRef = useRef<HTMLDivElement | null>(null);
  const cellRef = useRef<HTMLButtonElement | null>(null);
  const [viewportWidth, setViewportWidth] = useState(0);
  const [cellWidth, setCellWidth] = useState(0);
  const [firstVisiblePos, setFirstVisiblePos] = useState(0);

  const gap = 5;
  const visibleCount =
    cellWidth > 0
      ? Math.max(1, Math.floor((viewportWidth + gap) / (cellWidth + gap)))
      : 1;

  useEffect(() => {
    // We use the tune length as the source of truth before we have loaded the sequence.
    // We use the sequence itself as the source of truth thereafter.
    engine.getSequence(tuneLength).then((sequence) => {
      useStore.getState().setSequence(sequence);
    });
  }, [moduleId, tuneLength]);

  useEffect(() => {
    const container = containerRef.current;
    if (!container) return;
    const observer = new ResizeObserver(([entry]) => {
      setViewportWidth(entry.contentRect.width);
    });
    observer.observe(container);
    return () => observer.disconnect();
  }, []);

  useEffect(() => {
    if (cellRef.current) {
      setCellWidth(cellRef.current.offsetWidth);
    }
  }, [digits, moduleSequence.length]);

  useEffect(() => {
    setFirstVisiblePos((previous) => {
      if (sequencePos < previous) {
        // The current sequence position is left of the viewport.
        return sequencePos;
      }
      if (sequencePos >= previous + visibleCount) {
        // The current sequence position is right of the viewport.
        return sequencePos - visibleCount + 1;
      }
      const currentlyDisplayedCount = moduleSequence.length - previous;
      if (visibleCount > currentlyDisplayedCount) {
        // We can show more sequence positions than we currently are showing.
        return Math.max(previous - (visibleCount - currentlyDisplayedCount), 0);
      }
      // The current sequence position is already visible. Don't do anything!
      return previous;
    });
  }, [sequencePos, visibleCount]);

  useSyncSequenceWithTransport();

  const visibleSequence = moduleSequence.slice(
    firstVisiblePos,
    firstVisiblePos + visibleCount,
  );

  const InsertBeforeIcon = () => (
    <>
      <svg
        viewBox="0 0 24 24"
        width="24"
        height="24"
        fill="none"
        stroke="currentColor"
        strokeWidth="1.5"
      >
        <path d="M6 8v-2h12v12h-12v-2" />
        <path d="M6 9v6M3 12h6" />
      </svg>
      <span className="visually-hidden">Insert before</span>
    </>
  );

  const InsertAfterIcon = () => (
    <>
      <svg
        viewBox="0 0 24 24"
        width="24"
        height="24"
        fill="none"
        stroke="currentColor"
        strokeWidth="1.5"
      >
        <path d="M18 8v-2h-12v12h12v-2" />
        <path d="M18 9v6M15 12h6" />
      </svg>
      <span className="visually-hidden">Insert after</span>
    </>
  );

  const DeleteIcon = () => (
    <>
      <svg
        viewBox="0 0 24 24"
        width="24"
        height="24"
        fill="none"
        stroke="currentColor"
        strokeWidth="1.5"
      >
        <path d="M18 12v-6h-12v12h12v-6" />
        <path d="M9 9 L15 15 M15 9 L9 15" />
      </svg>
      <span className="visually-hidden">Delete</span>
    </>
  );

  const IncrementPatternButton = () => {
    return (
      <button
        type="button"
        title={message("incrementPatternHintText")}
        disabled={playing}
        className={`changePatternButton increment ${playing ? "disabled" : "enabled"}`}
        onClick={commands.incrementPatternAtCurrentPosition}
      >
        <svg
          xmlns="http://www.w3.org/2000/svg"
          height="24px"
          viewBox="0 -960 960 960"
          width="24px"
          fill="currentColor"
        >
          <path d="m280-400 200-200 200 200H280Z" />
        </svg>
      </button>
    );
  };

  const DecrementPatternButton = () => {
    return (
      <button
        type="button"
        title={message("decrementPatternHintText")}
        disabled={playing}
        className={`changePatternButton decrement ${playing ? "disabled" : "enabled"}`}
        onClick={commands.decrementPatternAtCurrentPosition}
      >
        <svg
          xmlns="http://www.w3.org/2000/svg"
          height="24px"
          viewBox="0 -960 960 960"
          width="24px"
          fill="currentColor"
        >
          <path d="M480-360 280-560h400L480-360Z" />
        </svg>
      </button>
    );
  };

  const renderSequencePosition = (
    patternNo: number,
    absolutePos: number,
    visibleIndex: number,
  ) => {
    const current = absolutePos === sequencePos ? "Current" : "";
    if (current)
      return (
        <div key={absolutePos} className="withPatternControls">
          <IncrementPatternButton />
          <button
            type="button"
            className="sequencePos current"
            style={{ "--sequence-digits": digits } as React.CSSProperties}
            ref={visibleIndex === 0 ? cellRef : undefined}
          >
            {patternNo.toString().padStart(digits, "0")}
          </button>
          <DecrementPatternButton />
        </div>
      );
    else
      return (
        <button
          type="button"
          title={messageFn("jumpToSequencePositionHintText")((absolutePos).toString())}
          key={absolutePos}
          className="sequencePos"
          style={{ "--sequence-digits": digits } as React.CSSProperties}
          ref={visibleIndex === 0 ? cellRef : undefined}
          onClick={() => commands.sequenceSeek(absolutePos)}
        >
          {patternNo.toString().padStart(digits, "0")}
        </button>
      );
  };

  return (
    <>
      <div className="sequenceView">
        <div className="currentPosition uiArea">
          <div className="position">{sequencePos}</div>
          <div className="tuneLength">({moduleSequence.length - 1})</div>
        </div>
        <div className="sequence uiArea" ref={containerRef}>
          {visibleSequence.map((patternNo, index) =>
            renderSequencePosition(patternNo, firstVisiblePos + index, index),
          )}
        </div>
        <div className="sequenceEditButtons uiArea">
          <button
            type="button"
            title={message("insertSequencePositionBeforeCurrentHintText")}
            disabled={playing}
            className={`left ${playing ? "disabled" : "enabled"}`}
            onClick={(event) =>
              commands.insertSequencePositionBefore(event.shiftKey)
            }
          >
            <InsertBeforeIcon />
          </button>
          <button
            type="button"
            title={message("insertSequencePositionAfterCurrentHintText")}
            disabled={playing}
            className={playing ? "disabled" : "enabled"}
            onClick={(event) =>
              commands.insertSequencePositionAfter(event.shiftKey)
            }
          >
            <InsertAfterIcon />
          </button>
          <button
            type="button"
            title={message("deleteSequencePositionHintText")}
            disabled={playing}
            className={`right ${playing ? "disabled" : "enabled"}`}
            onClick={commands.deleteSequencePosition}
          >
            <DeleteIcon />
          </button>
        </div>
      </div>
    </>
  );
}
