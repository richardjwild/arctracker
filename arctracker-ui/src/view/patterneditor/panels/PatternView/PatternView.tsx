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

import "./PatternView.css";
import { useStore } from "../../../../store/useStore.ts";
import React, { useEffect, useMemo, useRef, useState } from "react";
import { engine } from "../../../../engine/engine.ts";
import { animation } from "../../../../rendering/animation.ts";
import {
  Colours,
  getPatternContentDimensions,
  PatternRenderer,
} from "../../../../rendering/renderPattern.ts";
import useSyncCursorWithTransport from "../../../../hooks/useSyncCursorWithTransport.ts";
import { patternGrid } from "../../../../editing/patternGrid.ts";
import useSequencePosition from "../../../../hooks/useSequencePosition.ts";
import { commands } from "../../../../control/commands.ts";
import { HorizontalScroll, patternLayout } from "../../../../rendering/patternLayout.ts";
import { patternEvents } from "../../../../editing/patternEvents.ts";
import { Cursor } from "../../../../editing/cursor.ts";
import { hexadecimal } from "../../../../rendering/hexadecimal.ts";
import { KeyHandler } from "../../../../keyboard/keyHandler.ts";
import { useKeyboardHandler } from "../../../../hooks/useKeyboardHandler.ts";
import { useDevicePixelRatio } from "../../../../hooks/useDevicePixelRatio.ts";

type PanDrag = {
  track: number;
  pointerId: number;
  panning: number;
};

const wheelScrollThreshold = 40;
const panDragSensitivity = 1.75;
const panCentre = 128;
const panDetentWidth = 10;

function cssProperty(name: string): string {
  return getComputedStyle(document.documentElement)
    .getPropertyValue(name)
    .trim();
}

function normalisedWheelDelta(event: React.WheelEvent): number {
  switch (event.deltaMode) {
    case WheelEvent.DOM_DELTA_LINE:
      return event.deltaY * 16;
    case WheelEvent.DOM_DELTA_PAGE:
      return event.deltaY * window.innerHeight;
    case WheelEvent.DOM_DELTA_PIXEL:
    default:
      return event.deltaY;
  }
}

function resizeCanvas(
  canvas: HTMLCanvasElement,
  logicalWidth: number,
  logicalHeight: number,
  dpr: number,
) {
  canvas.width = logicalWidth * dpr;
  canvas.height = logicalHeight * dpr;
  canvas.style.width = `${logicalWidth}px`;
  canvas.style.height = `${logicalHeight}px`;
  const ctx = canvas.getContext("2d");
  ctx?.setTransform(dpr, 0, 0, dpr, 0, 0);
}

function getPatternIndex(): number {
  return useStore.getState().transportState.playing
    ? useStore.getState().transportState.patternIndex
    : patternGrid.currentPosition().patternIndex;
}

export default function PatternView() {
  const moduleId = useStore((state) => state.moduleId);
  const moduleVersion = useStore((state) => state.patternRevision);
  const numTracks = useStore((state) => state.module.numTracks);
  const setCurrentPattern = useStore((state) => state.setCurrentPattern);
  const playing = useStore((state) => state.transportState.playing);
  const effectsDisplayed = useStore((state) => state.effectsDisplayed);
  const cursorTrack = useStore((state) => state.editorState.cursorPosition.track);
  const trackPanning = useStore((state) => state.trackPanning);
  const editing = useStore((state) => state.editorState.editMode) === "patternEvents";
  const dpr = useDevicePixelRatio();
  const containerRef = useRef<HTMLDivElement | null>(null);
  const canvasRef = useRef<HTMLCanvasElement | null>(null);
  const canvasSizeRef = useRef({ width: 0, height: 0, dpr });
  const wheelDeltaRef = useRef(0);
  const panDragTrack = useRef<PanDrag | null>(null);
  const horizontalScroll = useRef<HorizontalScroll>({ firstVisibleTrack: 0, trackOffset: 0 });
  const [viewportSize, setViewportSize] = useState({ width: 0, height: 0 });
  const { patternNo, patternLength } = useSequencePosition();

  const coloursAtPlayhead = useMemo<Colours>(() => ({
    background: cssProperty("--colour-panel-bg"),
    beatLine: cssProperty("--colour-beat-line"),
    trackLaneSeparator: cssProperty("--colour-track-lane-separator"),
    trackHeaderMutedFg: cssProperty("--colour-track-header-muted-fg"),
    trackHeaderMutedBg: cssProperty("--colour-track-header-muted-bg"),
    trackHeaderNotMutedFg: cssProperty("--colour-track-header-not-muted-fg"),
    trackHeaderNotMutedBg: cssProperty("--colour-track-header-not-muted-bg"),
    trackFooterMutedFg: cssProperty("--colour-track-footer-muted-fg"),
    trackFooterMutedBg: cssProperty("--colour-track-footer-muted-bg"),
    trackFooterPanGuide: cssProperty("--colour-track-footer-pan-guide"),
    trackFooterPanMarker: cssProperty("--colour-track-footer-pan-marker"),
    trackFooterLeftLabel: cssProperty("--colour-track-footer-left-label"),
    trackFooterRightLabel: cssProperty("--colour-track-footer-right-label"),
    trackFooterNotMutedBg: cssProperty("--colour-track-footer-not-muted-bg"),
    playheadBackground: cssProperty("--colour-playhead"),
    text: cssProperty("--colour-pattern-text-bright"),
    channelMuted: cssProperty("--colour-pattern-text-channel-muted"),
    cursor: cssProperty("--colour-cursor"),
    cursorNonEdit: cssProperty("--colour-cursor-non-edit"),
    cursorText: cssProperty("--colour-cursor-text"),
    note: cssProperty("--colour-note-at-playhead"),
    sample: cssProperty("--colour-sample-at-playhead"),
    command: cssProperty("--colour-command-at-playhead"),
    effect: cssProperty("--colour-effect-at-playhead"),
    selectionBox: cssProperty("--colour-selection-fill"),
    selectionBoxOutline: cssProperty("--colour-selection-outline"),
  }), []);

  const coloursOffPlayhead = useMemo<Colours>(() => ({
    background: cssProperty("--colour-panel-bg"),
    beatLine: cssProperty("--colour-beat-line"),
    trackLaneSeparator: cssProperty("--colour-track-lane-separator"),
    trackHeaderMutedFg: cssProperty("--colour-track-header-muted-fg"),
    trackHeaderMutedBg: cssProperty("--colour-track-header-muted-bg"),
    trackHeaderNotMutedFg: cssProperty("--colour-track-header-not-muted-fg"),
    trackHeaderNotMutedBg: cssProperty("--colour-track-header-not-muted-bg"),
    trackFooterMutedFg: cssProperty("--colour-track-footer-muted-fg"),
    trackFooterMutedBg: cssProperty("--colour-track-footer-muted-bg"),
    trackFooterPanGuide: cssProperty("--colour-track-footer-pan-guide"),
    trackFooterPanMarker: cssProperty("--colour-track-footer-pan-marker"),
    trackFooterLeftLabel: cssProperty("--colour-track-footer-left-label"),
    trackFooterRightLabel: cssProperty("--colour-track-footer-right-label"),
    trackFooterNotMutedBg: cssProperty("--colour-track-footer-not-muted-bg"),
    playheadBackground: cssProperty("--colour-playhead"),
    text: cssProperty("--colour-pattern-text-muted"),
    channelMuted: cssProperty("--colour-pattern-text-channel-muted"),
    cursor: cssProperty("--colour-cursor"),
    cursorNonEdit: cssProperty("--colour-cursor-non-edit"),
    cursorText: cssProperty("--colour-cursor-text"),
    note: cssProperty("--colour-note"),
    sample: cssProperty("--colour-sample"),
    command: cssProperty("--colour-command"),
    effect: cssProperty("--colour-effect"),
    selectionBox: cssProperty("--colour-selection-fill"),
    selectionBoxOutline: cssProperty("--colour-selection-outline"),
  }), []);

  const trackHeaderFont = useMemo(() => cssProperty("--font-track-header"), []);
  const patternDataFont = useMemo(() => cssProperty("--font-pattern-data"), []);

  const ensureCanvasSize = (
    canvas: HTMLCanvasElement,
    minWidth: number,
    minHeight: number,
    dpr: number,
  ) => {
    const current = canvasSizeRef.current;
    if (current.width >= minWidth && current.height >= minHeight && current.dpr === dpr) {
      return;
    }

    const nextWidth = Math.max(current.width, minWidth);
    const nextHeight = Math.max(current.height, minHeight);

    resizeCanvas(canvas, nextWidth, nextHeight, dpr);

    canvasSizeRef.current = {
      width: nextWidth,
      height: nextHeight,
      dpr,
    };
  };

  const getPatternViewRenderer = (ctx: CanvasRenderingContext2D) => {
    const patternRenderer = new PatternRenderer(
      ctx,
      coloursAtPlayhead,
      coloursOffPlayhead,
      trackHeaderFont,
      patternDataFont,
      numTracks,
      effectsDisplayed,
      viewportSize,
      horizontalScroll.current,
    );
    // The horizontal scroll may have been updated by the new pattern renderer, remember it for next time.
    horizontalScroll.current = patternRenderer.getHorizontalScroll();
    return () => {
      const { track, field } = useStore.getState().editorState.cursorPosition;
      patternRenderer.renderPattern({
        playheadIndex: getPatternIndex(),
        pattern: useStore.getState().currentPattern,
        linesPerBeat: useStore.getState().module.linesPerBeat,
        trackMuteState: useStore.getState().trackMuteState,
        trackPanning: useStore.getState().trackPanning,
        cursorTrack: track,
        cursorField: field,
        editing: patternEvents.editing(),
        patternSelection: useStore.getState().patternSelection,
      });
    };
  };

  const handleKeys: KeyHandler = (e) => {
    if (!patternEvents.editing()) return false;
    const cursorField = new Cursor().currentField();
    if (cursorField.field === "sampleHigh" || cursorField.field === "sampleLow") {
      const numberValue = hexadecimal.fromHexDigit(e.key);
      if (numberValue === null) return false;
      commands.editSampleField(cursorField, e.key);
      return true;
    } else if (cursorField.field === "effectCode1" || cursorField.field === "effectCode2") {
      if (e.metaKey || e.ctrlKey || !/^[0-9A-Za-z]$/i.test(e.key)) return false;
      commands.editEffectCode(cursorField, e.key);
      return true;
    } else if (cursorField.field === "effectData1" || cursorField.field === "effectData2") {
      const numberValue = hexadecimal.fromHexDigit(e.key);
      if (numberValue === null) return false;
      commands.editEffectData(cursorField, e.key);
      return true;
    }
    return false;
  };

  const handleWheel = (event: React.WheelEvent<HTMLCanvasElement>) => {
    event.preventDefault();
    wheelDeltaRef.current += normalisedWheelDelta(event);
    while (wheelDeltaRef.current >= wheelScrollThreshold) {
      commands.patternGridDown(false);
      wheelDeltaRef.current -= wheelScrollThreshold;
    }
    while (wheelDeltaRef.current <= -wheelScrollThreshold) {
      commands.patternGridUp(false);
      wheelDeltaRef.current += wheelScrollThreshold;
    }
  };

  const handleClick = (event: React.MouseEvent<HTMLCanvasElement>) => {
    event.preventDefault();
    const container = containerRef.current;
    if (!container) return;
    const boundingRect = event.currentTarget.getBoundingClientRect();
    const pointerX = event.clientX - boundingRect.left;
    const pointerY = event.clientY - boundingRect.top;
    const playheadIndex = getPatternIndex();
    const patternLength = useStore.getState().currentPattern.lines.length;
    const clickedPosition = patternLayout.pointerClickedOn(
      pointerX,
      pointerY,
      { width: container.clientWidth, height: container.clientHeight },
      horizontalScroll.current,
      playheadIndex,
      numTracks,
      effectsDisplayed,
      patternLength,
    );
    if (!clickedPosition) return;
    switch (clickedPosition.objectType) {
      case "trackHeader":
        commands.toggleTrackMute(clickedPosition.track);
        break;
      case "patternEvent":
        if (!playing) {
          commands.patternGridJumpToLocation(
            clickedPosition.event.track,
            clickedPosition.event.patternIndex,
            event.shiftKey,
          );
        }
        break;
    }
  };

  const handlePointerDown = (event: React.PointerEvent<HTMLCanvasElement>) => {
    event.preventDefault();
    const container = containerRef.current;
    if (!container) return;
    const boundingRect = event.currentTarget.getBoundingClientRect();
    const pointerX = event.clientX - boundingRect.left;
    const pointerY = event.clientY - boundingRect.top;
    const playheadIndex = getPatternIndex();
    const clickedPosition = patternLayout.pointerClickedOn(
      pointerX,
      pointerY,
      { width: container.clientWidth, height: container.clientHeight },
      horizontalScroll.current,
      playheadIndex,
      numTracks,
      effectsDisplayed,
      patternLength,
    );
    if (clickedPosition && clickedPosition.objectType === "trackFooter") {
      panDragTrack.current = {
        track: clickedPosition.track,
        pointerId: event.pointerId,
        panning: trackPanning[clickedPosition.track],
      };
      document.body.classList.add("sliderDragging");
      event.currentTarget.setPointerCapture(event.pointerId);
    }
  };

  const handlePointerMove = (event: React.PointerEvent<HTMLCanvasElement>) => {
    if (event.pointerId !== panDragTrack.current?.pointerId) return;
    const drag = panDragTrack.current;
    const newPanning = Math.max(1, Math.min(255, drag.panning + event.movementX * panDragSensitivity));
    drag.panning = newPanning;
    const panningWithDetent = newPanning >= panCentre - panDetentWidth && newPanning <= panCentre + panDetentWidth
      ? panCentre
      : newPanning;
    void engine.setPanning(drag.track, Math.round(panningWithDetent));
  };

  const handlePointerUp = (event: React.PointerEvent<HTMLCanvasElement>) => {
    if (event.pointerId !== panDragTrack.current?.pointerId) return;
    panDragTrack.current = null;
    document.body.classList.remove("sliderDragging");
  };

  useKeyboardHandler(handleKeys, editing);

  useEffect(() => {
    // Register the pattern renderer.
    const canvas = canvasRef.current;
    if (!canvas) return;
    const ctx = canvas.getContext("2d");
    if (!ctx) return;
    const container = containerRef.current;
    if (!container) return;
    const viewportWidth = container.clientWidth;
    const viewportHeight = container.clientHeight;
    const { contentWidth } = getPatternContentDimensions(
      { width: viewportWidth, height: viewportHeight },
      numTracks,
      effectsDisplayed,
    );
    const logicalWidth = Math.max(contentWidth, viewportWidth);
    ensureCanvasSize(canvas, logicalWidth * 1.5, viewportHeight * 1.5, dpr);
    const renderPatternView = getPatternViewRenderer(ctx);
    return animation.registerRenderer(() => renderPatternView());
  }, [
    trackHeaderFont,
    patternDataFont,
    coloursAtPlayhead.background,
    coloursAtPlayhead.beatLine,
    coloursAtPlayhead.trackLaneSeparator,
    coloursAtPlayhead.trackHeaderMutedFg,
    coloursAtPlayhead.trackHeaderMutedBg,
    coloursAtPlayhead.trackHeaderNotMutedFg,
    coloursAtPlayhead.trackHeaderNotMutedBg,
    coloursAtPlayhead.trackFooterMutedFg,
    coloursAtPlayhead.trackFooterMutedBg,
    coloursAtPlayhead.trackFooterPanGuide,
    coloursAtPlayhead.trackFooterPanMarker,
    coloursAtPlayhead.trackFooterLeftLabel,
    coloursAtPlayhead.trackFooterRightLabel,
    coloursAtPlayhead.trackFooterNotMutedBg,
    coloursAtPlayhead.playheadBackground,
    coloursAtPlayhead.text,
    coloursAtPlayhead.channelMuted,
    coloursAtPlayhead.cursor,
    coloursAtPlayhead.cursorNonEdit,
    coloursAtPlayhead.cursorText,
    coloursAtPlayhead.note,
    coloursAtPlayhead.sample,
    coloursAtPlayhead.effect,
    coloursAtPlayhead.selectionBox,
    coloursAtPlayhead.selectionBoxOutline,
    coloursOffPlayhead.background,
    coloursOffPlayhead.beatLine,
    coloursOffPlayhead.trackLaneSeparator,
    coloursOffPlayhead.trackHeaderMutedFg,
    coloursOffPlayhead.trackHeaderMutedBg,
    coloursOffPlayhead.trackHeaderNotMutedFg,
    coloursOffPlayhead.trackHeaderNotMutedBg,
    coloursOffPlayhead.trackFooterMutedFg,
    coloursOffPlayhead.trackFooterMutedBg,
    coloursAtPlayhead.trackFooterPanGuide,
    coloursAtPlayhead.trackFooterPanMarker,
    coloursAtPlayhead.trackFooterLeftLabel,
    coloursAtPlayhead.trackFooterRightLabel,
    coloursOffPlayhead.trackFooterNotMutedBg,
    coloursOffPlayhead.playheadBackground,
    coloursOffPlayhead.text,
    coloursOffPlayhead.channelMuted,
    coloursOffPlayhead.cursor,
    coloursOffPlayhead.cursorNonEdit,
    coloursOffPlayhead.cursorText,
    coloursOffPlayhead.note,
    coloursOffPlayhead.sample,
    coloursOffPlayhead.effect,
    coloursOffPlayhead.selectionBox,
    coloursOffPlayhead.selectionBoxOutline,
    numTracks,
    effectsDisplayed,
    cursorTrack,
    viewportSize.width,
    viewportSize.height,
    dpr,
  ]);

  useEffect(() => {
    // Keep updated with the current width/height of the viewport.
    const container = containerRef.current;
    if (!container) return;
    const observer = new ResizeObserver(([entry]) => {
      setViewportSize({
        width: entry.contentRect.width,
        height: entry.contentRect.height,
      });
      const canvas = canvasRef.current;
      if (canvas) {
        const { contentWidth } = getPatternContentDimensions(
          viewportSize,
          numTracks,
          effectsDisplayed,
        );
        const width = Math.max(contentWidth, entry.contentRect.width);
        const height = entry.contentRect.height;
        ensureCanvasSize(canvas, width, height, dpr);
      }
    });
    observer.observe(container);
    return () => observer.disconnect();
  }, [numTracks, effectsDisplayed, dpr]);

  useEffect(() => {
    // Get the current pattern whenever it changes and we are not playing.
    if (!playing && patternLength > 0 && numTracks > 0)
      engine
        .getPattern(patternNo, patternLength, numTracks)
        .then((patternLines) =>
          setCurrentPattern({ patternNo, lines: patternLines }),
        );
  }, [
    moduleId,
    moduleVersion,
    patternNo,
    patternLength,
    numTracks,
    setCurrentPattern,
  ]);

  useSyncCursorWithTransport();

  return (
    <div ref={containerRef} className="patternView uiArea" id="patternView">
      <canvas
        className="uiArea"
        ref={canvasRef}
        onWheel={handleWheel}
        onClick={handleClick}
        onPointerDown={handlePointerDown}
        onPointerMove={handlePointerMove}
        onPointerUp={handlePointerUp}
        onPointerCancel={handlePointerUp}
        width="1024"
        height="1024"
      />
    </div>
  );
}
