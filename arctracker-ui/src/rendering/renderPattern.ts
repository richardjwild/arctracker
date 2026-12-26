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

import { CurrentPattern } from "../transport/transport.ts";
import {
  Cursor,
  FIELDS_PER_EFFECT,
  FIRST_EFFECT_FIELD,
  NOTE_FIELD,
  SAMPLE_HIGH_FIELD,
  SAMPLE_LOW_FIELD,
} from "../editing/cursor.ts";
import { hexadecimal } from "./hexadecimal.ts";
import { PatternSelection, selection } from "../editing/selection.ts";
import { Effect, PatternEvent, patternEvents, PatternLine } from "../editing/patternEvents.ts";
import { notes } from "./notes.ts";
import { GridViewportFit, HorizontalScroll, PatternLayout, patternLayout } from "./patternLayout.ts";

type ViewportSize = { width: number; height: number };

export type PatternContentDimensions = {
  contentWidth: number;
  contentHeight: number;
};

export function getPatternContentDimensions(
  viewportSize: ViewportSize,
  numTracks: number,
  effectsDisplayed: number[],
): PatternContentDimensions {
  const layout = patternLayout.getPatternLayout(viewportSize, effectsDisplayed);
  let eventsWidth = 0;
  for (let track = 0; track < numTracks; track++)
    eventsWidth += layout.getEventWidth(track);
  return {
    contentWidth:
      layout.leftPadding + layout.rowNumberWidth + eventsWidth,
    contentHeight: layout.maxLines * layout.rowHeight,
  };
}

export type Colours = {
  background: string;
  beatLine: string;
  trackLaneSeparator: string;
  trackHeaderMutedFg: string;
  trackHeaderMutedBg: string;
  trackHeaderNotMutedFg: string;
  trackHeaderNotMutedBg: string;
  trackFooterMutedFg: string;
  trackFooterMutedBg: string;
  trackFooterPanGuide: string;
  trackFooterLeftLabel: string;
  trackFooterRightLabel: string;
  trackFooterPanMarker: string;
  trackFooterNotMutedBg: string;
  playheadBackground: string;
  text: string;
  channelMuted: string;
  cursor: string;
  cursorNonEdit: string;
  cursorText: string;
  note: string;
  sample: string;
  command: string;
  effect: string;
  selectionBox: string;
  selectionBoxOutline: string;
};

const FULL_CIRCLE = 2 * Math.PI;
const FADE_HEIGHT = 10;

export type RenderPatternView = {
  playheadIndex: number;
  pattern: CurrentPattern;
  linesPerBeat: number;
  trackMuteState: boolean[];
  trackPanning: number[];
  cursorTrack: number;
  cursorField: number;
  editing: boolean;
  patternSelection: PatternSelection | null;
};

export class PatternRenderer {
  private ctx: CanvasRenderingContext2D;
  private readonly coloursAtPlayhead: Colours;
  private readonly coloursOffPlayhead: Colours;
  private readonly trackHeaderFont: string;
  private readonly patternDataFont: string;
  private readonly numTracks: number;
  private readonly effectsDisplayed: number[];
  private readonly viewportSize: ViewportSize;
  private readonly layout: PatternLayout;
  private readonly gridViewportFit: GridViewportFit;
  private readonly topFade: CanvasGradient;
  private readonly bottomFade: CanvasGradient;
  private glyphOffsetY: number = 0;

  public constructor(
    ctx: CanvasRenderingContext2D,
    coloursAtPlayhead: Colours,
    coloursOffPlayhead: Colours,
    trackHeaderFont: string,
    patternDataFont: string,
    numTracks: number,
    effectsDisplayed: number[],
    viewportSize: ViewportSize,
    horizontalScroll: HorizontalScroll,
  ) {
    this.ctx = ctx;
    this.coloursAtPlayhead = coloursAtPlayhead;
    this.coloursOffPlayhead = coloursOffPlayhead;
    this.trackHeaderFont = trackHeaderFont;
    this.patternDataFont = patternDataFont;
    this.numTracks = numTracks;
    this.effectsDisplayed = effectsDisplayed;
    this.viewportSize = viewportSize;
    this.layout = patternLayout.getPatternLayout(viewportSize, effectsDisplayed);
    this.gridViewportFit = patternLayout.calculateGridViewportFit(
      viewportSize,
      this.layout,
      numTracks,
      horizontalScroll.firstVisibleTrack,
      horizontalScroll.trackOffset,
    );
    this.ctx.textBaseline = "top";
    this.topFade = this.createTopFade();
    this.bottomFade = this.createBottomFade();
    this.measureText();
  }

  private measureText() {
    const { fontBoundingBoxAscent } = this.ctx.measureText("C");
    this.glyphOffsetY = fontBoundingBoxAscent;
  }

  private createTopFade(): CanvasGradient {
    let fade = this.ctx.createLinearGradient(0, this.layout.trackHeaderHeight + FADE_HEIGHT, 0, this.layout.trackHeaderHeight);
    fade.addColorStop(0, `${this.colours().background}00`);
    fade.addColorStop(1, this.colours().background);
    return fade;
  }

  private createBottomFade(): CanvasGradient {
    let fade = this.ctx.createLinearGradient(0, this.layout.viewportSize.height - this.layout.trackFooterHeight - FADE_HEIGHT, 0, this.layout.viewportSize.height - this.layout.trackFooterHeight);
    fade.addColorStop(1, this.colours().background);
    fade.addColorStop(0, `${this.colours().background}00`);
    return fade;
  }

  public renderPattern(view: RenderPatternView) {
    try {
      this.clearCanvas();
      if (view.linesPerBeat > 0) this.renderBeatLines(view);
      this.renderTrackLanes();
      this.renderPlayhead();
      if (view.patternSelection) this.renderSelection(view);
      this.renderCursor(view);
      this.renderPatternLines(view);
      this.renderTrackHeaders(view);
      this.renderTrackFooters(view);
      this.renderFades();
      this.renderRowNumberLane();
    } catch (err) {
      this.renderError(err);
    }
  }

  public getHorizontalScroll(): HorizontalScroll {
    return {
      firstVisibleTrack: this.gridViewportFit.firstVisibleTrack,
      trackOffset: this.gridViewportFit.trackOffset,
    };
  }

  private clearCanvas() {
    this.ctx.clearRect(0, 0, this.viewportSize.width, this.viewportSize.height);
  }

  private renderBeatLines(view: RenderPatternView) {
    let y = this.layout.trackHeaderHeight + this.gridViewportFit.lineOffset;
    let width = this.layout.leftPadding + this.layout.rowNumberWidth - this.layout.glyphWidth;
    for (let track = this.gridViewportFit.firstVisibleTrack; track <= this.gridViewportFit.lastVisibleTrack; track++) {
      width += this.layout.getEventWidth(track);
    }
    for (let screenLine = 0; screenLine < this.gridViewportFit.linesToShow; screenLine++) {
      const patternIndex = view.playheadIndex - this.gridViewportFit.playheadLocationOnScreen + screenLine;
      const atPlayhead = (patternIndex === view.playheadIndex);
      if (patternIndex >= 0 && patternIndex < view.pattern.lines.length && patternIndex % view.linesPerBeat === 0) {
        const lineY = atPlayhead ? y + this.layout.playheadPadding : y;
        this.withFillStyle(this.colours().beatLine)
          .fillRect(0, lineY, width, this.layout.rowHeight);
      }
      y += atPlayhead
        ? this.layout.rowHeight + 2 * this.layout.playheadPadding
        : this.layout.rowHeight;
    }
  }

  private renderTrackLanes() {
    let x = this.layout.gutterWidth + this.gridViewportFit.trackOffset;
    for (let track = 0; track <= this.numTracks; track++) {
      x += this.renderTrackLane(x, track);
    }
  }

  private renderTrackHeaders(view: RenderPatternView) {
    let x = this.layout.gutterWidth + this.gridViewportFit.trackOffset;
    this.withFont(this.trackHeaderFont);
    for (let track = 0; track <= this.numTracks; track++) {
      x += this.renderTrackHeader(x, track, view.trackMuteState[track]);
    }
    this.withFillStyle(this.colours().background)
      .fillRect(0, 0, this.layout.gutterWidth, this.layout.trackHeaderHeight);
  }

  private renderTrackFooters(view: RenderPatternView) {
    let x = this.layout.gutterWidth + this.gridViewportFit.trackOffset;
    this.withFont(this.trackHeaderFont);
    for (let track = 0; track <= this.numTracks; track++) {
      x += this.renderTrackFooter(view, x, track, view.trackMuteState[track]);
    }
    this.withFillStyle(this.colours().background)
      .fillRect(0, this.layout.viewportSize.height - this.layout.trackFooterHeight, this.layout.gutterWidth, this.layout.trackFooterHeight);
  }

  private renderPlayhead() {
    const y = this.layout.trackHeaderHeight + this.gridViewportFit.lineOffset
      + this.gridViewportFit.playheadLocationOnScreen * this.layout.rowHeight;
    this.withFillStyle(this.colours().playheadBackground)
      .fillRect(0, y, this.viewportSize.width, this.layout.rowHeight + this.layout.playheadPadding * 2);
  }

  private renderSelection(view: RenderPatternView) {
    const bounds = selection.patternSelectionBounds();
    if (!bounds) return;
    let boxLeft = this.layout.rowNumberWidth + this.gridViewportFit.trackOffset;
    for (let track = this.gridViewportFit.firstVisibleTrack; track < bounds.left; track++)
      boxLeft += this.layout.getEventWidth(track);
    let boxWidth = 0;
    for (let track = Math.max(bounds.left, this.gridViewportFit.firstVisibleTrack); track <= bounds.right; track++)
      boxWidth += this.layout.getEventWidth(track);
    const rowOffsetFromPlayhead = bounds.top - view.playheadIndex;
    const top = (this.gridViewportFit.playheadLocationOnScreen + rowOffsetFromPlayhead)
      * this.layout.rowHeight
      + this.layout.trackHeaderHeight
      + this.gridViewportFit.lineOffset;
    const boxHeight = (bounds.bottom - bounds.top + 1) * this.layout.rowHeight + this.layout.playheadPadding * 2;
    this.withFillStyle(this.colours().selectionBox).fillRect(boxLeft, top, boxWidth, boxHeight);
    this.withStrokeStyle(this.colours().selectionBoxOutline).strokeRect(boxLeft, top, boxWidth, boxHeight);
  }

  private renderCursor(view: RenderPatternView) {
    const cursorTrack = view.cursorTrack;
    let x = this.layout.leftPadding + this.layout.rowNumberWidth + this.gridViewportFit.trackOffset;
    for (let track = this.gridViewportFit.firstVisibleTrack; track < cursorTrack; track++) {
      x += this.layout.getEventWidth(track);
    }
    const y = this.layout.trackHeaderHeight + this.gridViewportFit.lineOffset
      + (this.gridViewportFit.playheadLocationOnScreen * this.layout.rowHeight)
      + this.layout.playheadPadding;
    if (view.editing) this.renderEditCursor(x, y, cursorTrack);
    else this.renderNonEditCursor(x, y, cursorTrack);
  }

  private renderNonEditCursor(x: number, y: number, cursorTrack: number) {
    this.withFillStyle(this.colours().cursorNonEdit).fillRect(
      x - this.layout.glyphWidth + 1,
      y - this.layout.playheadPadding,
      this.layout.getEventWidth(cursorTrack) - 1,
      this.layout.rowHeight + this.layout.playheadPadding * 2
    );
  }

  private renderEditCursor(x: number, y: number, cursorTrack: number) {
    this.withStrokeStyle(this.colours().cursor).withLineWidth(2).strokeRect(
      x - this.layout.glyphWidth + 1,
      y - this.layout.playheadPadding,
      this.layout.getEventWidth(cursorTrack) - 1,
      this.layout.rowHeight + this.layout.playheadPadding * 2
    );
    let cursorX = this.layout.leftPadding + x - this.layout.glyphWidth;
    let cursorWidth = this.layout.glyphWidth;
    const cursor = new Cursor();
    const cursorField = cursor.currentField();
    const effectLaneWidth = FIELDS_PER_EFFECT + 1;
    if (cursorField.field === "note") {
      cursorWidth = this.layout.noteWidth + 1;
    } else if (cursorField.field === "sampleHigh") {
      cursorX += this.layout.noteWidth + this.layout.glyphWidth;
    } else if (cursorField.field === "sampleLow") {
      cursorX += this.layout.noteWidth + this.layout.glyphWidth * 2;
    } else if (cursorField.field === "effectCode1") {
      cursorX += this.layout.noteWidth + this.layout.glyphWidth * (4 + cursorField.effectIndex * effectLaneWidth);
    } else if (cursorField.field === "effectCode2") {
      cursorX += this.layout.noteWidth + this.layout.glyphWidth * (5 + cursorField.effectIndex * effectLaneWidth);
    } else if (cursorField.field === "effectData1") {
      cursorX += this.layout.noteWidth + this.layout.glyphWidth * (6 + cursorField.effectIndex * effectLaneWidth);
    } else if (cursorField.field === "effectData2") {
      cursorX += this.layout.noteWidth + this.layout.glyphWidth * (7 + cursorField.effectIndex * effectLaneWidth);
    }
    this.withFillStyle(this.colours().cursor)
      .fillRect(cursorX, y, cursorWidth, this.layout.rowHeight);
  }

  private renderPatternLines(view: RenderPatternView) {
    this.withFont(this.patternDataFont).withLineWidth(1);
    let y = this.layout.trackHeaderHeight + this.gridViewportFit.lineOffset;
    for (let screenLine = 0; screenLine < this.gridViewportFit.linesToShow; screenLine++) {
      const patternIndex = view.playheadIndex - this.gridViewportFit.playheadLocationOnScreen + screenLine;
      const patternLine =
        patternIndex >= 0 && patternIndex < view.pattern.lines.length
          ? view.pattern.lines[patternIndex]
          : null;
      const atPlayhead = (patternIndex === view.playheadIndex);
      y += this.renderPatternLine(view, patternLine, y, atPlayhead);
    }
  }

  private renderRowNumberLane() {
    this.withStrokeStyle(this.colours().trackLaneSeparator)
      .withLineWidth(1)
      .strokePath([
        { x: this.layout.gutterWidth, y: 0 },
        { x: this.layout.gutterWidth, y: this.viewportSize.height },
      ]);
  }

  private renderTrackLane(trackX: number, track: number): number {
    const trackWidth = this.layout.getEventWidth(track);
    if (track < this.gridViewportFit.firstVisibleTrack || track > this.gridViewportFit.lastVisibleTrack)
      return 0;
    this.withStrokeStyle(this.colours().trackLaneSeparator)
      .withLineWidth(1)
      .strokePath([
        { x: trackX + trackWidth, y: this.layout.trackHeaderHeight },
        { x: trackX + trackWidth, y: this.viewportSize.height - this.layout.trackFooterHeight },
      ]);
    return trackWidth;
  }

  private renderTrackHeader(trackX: number, track: number, muted: boolean): number {
    const fgColour = muted ? this.colours().trackHeaderMutedFg : this.colours().trackHeaderNotMutedFg;
    const bgColour = muted ? this.colours().trackHeaderMutedBg : this.colours().trackHeaderNotMutedBg;
    const trackWidth = this.layout.getEventWidth(track);
    if (track < this.gridViewportFit.firstVisibleTrack || track > this.gridViewportFit.lastVisibleTrack)
      return 0;
    this.withFillStyle(bgColour)
      .fillRect(trackX + 1, 0, trackWidth - 1, this.layout.trackHeaderHeight);
    this.withFillStyle(fgColour).renderGlyph(
      (track + 1).toString(),
      trackX + this.layout.glyphWidth / 2,
      2,
    );
    if (muted) this.renderMutedIcon(trackX + trackWidth - 14, 3);
    else this.renderNotMutedIcon(trackX + trackWidth - 14, 3);
    return trackWidth;
  }

  private renderTrackFooter(view: RenderPatternView, trackX: number, track: number, muted: boolean): number {
    const trackWidth = this.layout.getEventWidth(track);
    if (track < this.gridViewportFit.firstVisibleTrack || track > this.gridViewportFit.lastVisibleTrack)
      return 0;
    const centreX = trackX - 1 + trackWidth / 2;
    const sliderThrow = (trackWidth - this.layout.glyphWidth * 5) / 2;
    const trackPanning =
      track >= 0 && track < view.trackPanning.length
        ? view.trackPanning[track] - 128
        : 0;
    const deflection = sliderThrow * trackPanning / 127;
    this.withFillStyle(muted ? this.colours().trackFooterMutedBg : this.colours().trackFooterNotMutedBg)
      .fillRect(trackX + 1, this.layout.viewportSize.height - this.layout.trackFooterHeight, trackWidth - 1, this.layout.trackFooterHeight);
    this.withStrokeStyle(muted ? this.colours().trackFooterMutedFg : this.colours().trackFooterPanGuide).withLineWidth(1)
      .strokePath([
        {x: centreX - sliderThrow, y: 0.5 + this.layout.viewportSize.height - this.layout.trackFooterHeight / 2},
        {x: centreX + sliderThrow, y: 0.5 + this.layout.viewportSize.height - this.layout.trackFooterHeight / 2},
      ])
      .strokePath([
        {x: centreX, y: this.layout.viewportSize.height - this.layout.trackFooterHeight + 5},
        {x: centreX, y: this.layout.viewportSize.height - 5},
      ]);
    this.withFillStyle(muted ? this.colours().trackFooterMutedFg : this.colours().trackFooterLeftLabel)
      .renderGlyph(
        "L",
        trackX + this.layout.glyphWidth + 1,
        this.layout.viewportSize.height - this.layout.trackFooterHeight + 5,
      );
    this.withFillStyle(muted ? this.colours().trackFooterMutedFg : this.colours().trackFooterRightLabel)
      .renderGlyph(
        "R",
        trackX + trackWidth - this.layout.glyphWidth * 2 + 2,
        this.layout.viewportSize.height - this.layout.trackFooterHeight + 5,
      );
    this.withFillStyle(muted ? this.colours().trackFooterMutedFg : this.colours().trackFooterPanMarker)
      .fillCircle(1 + centreX + deflection, 1 + this.layout.viewportSize.height - this.layout.trackFooterHeight / 2, 5);
    return trackWidth;
  }

  private renderMutedIcon(x: number, y: number) {
    this.withStrokeStyle(this.colours().trackHeaderMutedFg).withLineWidth(1)
      .strokePath([
        {x: x, y: y + 2},
        {x: x + 10, y: y + 12},
      ])
      .strokePath([
        {x: x + 10, y: y + 2},
        {x: x, y: y + 12},
      ])
  }

  private renderNotMutedIcon(x: number, y: number) {
    this.withStrokeStyle(this.colours().trackHeaderNotMutedFg).withLineWidth(1)
      .strokePath([
        {x: x, y: y + 2},
        {x: x + 4, y: y + 5},
        {x: x + 8, y: y + 5},
        {x: x + 8, y: y + 10},
        {x: x + 4, y: y + 10},
        {x: x, y: y + 13},
      ]);
  }

  private renderPatternLine(view: RenderPatternView, line: PatternLine | null, y: number, atPlayhead: boolean): number {
    if (line) {
      const rowNumber = Number(line.row).toString().padStart(3, " ");
      const eventY = atPlayhead ? y + this.layout.playheadPadding : y;
      let x = this.layout.leftPadding + this.layout.rowNumberWidth + this.gridViewportFit.trackOffset;
      let track = 0;
      for (const event of line.events) {
        x += this.renderEvent(view, track, event, x, eventY, atPlayhead);
        track++;
      }
      this.renderRowNumber(rowNumber, eventY, atPlayhead);
    }
    return atPlayhead
      ? this.layout.rowHeight + 2 * this.layout.playheadPadding
      : this.layout.rowHeight;
  }

  private renderRowNumber(rowNumber: string, y: number, atPlayhead: boolean): number {
    this.withFillStyle(atPlayhead ? this.colours().playheadBackground : this.colours().background)
      .fillRect(0, y, this.layout.rowNumberWidth, this.layout.rowHeight + (atPlayhead ? this.layout.playheadPadding * 2 : 0));
    const x = this.layout.leftPadding;
    this.withFillStyle(this.colours(atPlayhead).text)
      .renderGlyph(rowNumber.charAt(0), x, y)
      .renderGlyph(rowNumber.charAt(1), x + this.layout.glyphWidth, y)
      .renderGlyph(rowNumber.charAt(2), x + this.layout.glyphWidth * 2, y);
    return this.layout.rowNumberWidth;
  }

  private renderEvent(view: RenderPatternView, track: number, event: PatternEvent, x: number, y: number, atPlayhead: boolean): number {
    if (track < this.gridViewportFit.firstVisibleTrack || track > this.gridViewportFit.lastVisibleTrack)
      return 0;
    const cursorOnEvent = (atPlayhead && patternEvents.editing() && track === view.cursorTrack);
    const muted = view.trackMuteState[track];
    x += this.renderNote(view, x, y, event.note, atPlayhead, cursorOnEvent, muted);
    x += this.renderSample(view, x, y, event.sampleNo, atPlayhead, cursorOnEvent, muted);
    for (let effectIndex = 0; effectIndex < this.effectsDisplayed[track]; effectIndex++) {
      x += this.renderEffect(view, x, y, effectIndex, event.effects[effectIndex], atPlayhead, cursorOnEvent, muted);
    }
    return this.layout.getEventWidth(track);
  }

  private renderNote(view: RenderPatternView, x: number, y: number, note: number, atPlayhead: boolean, cursorOnEvent: boolean, muted: boolean): number {
    const noteStr = notes.toString(note);
    let colour;
    if (muted)
      colour = this.colours().channelMuted;
    else if (cursorOnEvent && view.cursorField === NOTE_FIELD)
      colour = this.colours().cursorText;
    else if (note === 0)
      colour = this.colours(atPlayhead).text;
    else
      colour = this.colours(atPlayhead).note;
    if (noteStr === "–––") {
      const offset = this.layout.rowHeight / 2;
      const width = this.layout.noteWidth - 1;
      this.withStrokeStyle(colour).strokePath([{ x: x + 1, y: y + offset },{ x: x + width, y: y + offset }]);
      return this.layout.noteWidth + this.layout.glyphWidth;
    }
    if (noteStr.length === 2)
      this.withFillStyle(colour)
        .renderGlyph(noteStr.charAt(0), x, y)
        .renderGlyph(noteStr.charAt(1), x + this.layout.glyphWidth, y);
    else if (noteStr.length === 3)
      this.withFillStyle(colour)
        .renderGlyph(noteStr.charAt(0), x, y)
        .renderGlyph(noteStr.charAt(1), x - 2 + this.layout.glyphWidth, y)
        .renderGlyph(noteStr.charAt(2), x - 4 + this.layout.glyphWidth * 2, y);
    return this.layout.noteWidth + this.layout.glyphWidth;
  }

  private renderSample(view: RenderPatternView, x: number, y: number, sampleNo: number, atPlayhead: boolean, cursorOnEvent: boolean, muted: boolean) {
    if (sampleNo === 0) {
      x += this.renderSampleDigit(view, x, y, null, SAMPLE_HIGH_FIELD, atPlayhead, cursorOnEvent, muted);
      this.renderSampleDigit(view, x, y, null, SAMPLE_LOW_FIELD, atPlayhead, cursorOnEvent, muted);
    } else {
      const sampleNumber = hexadecimal.toHex(sampleNo, 2);
      x += this.renderSampleDigit(view, x, y, sampleNumber.charAt(0), SAMPLE_HIGH_FIELD, atPlayhead, cursorOnEvent, muted);
      this.renderSampleDigit(view, x, y, sampleNumber.charAt(1), SAMPLE_LOW_FIELD, atPlayhead, cursorOnEvent, muted);
    }
    return this.layout.glyphWidth * 3;
  }

  private renderSampleDigit(view: RenderPatternView, x: number, y: number, digit: string | null, field: number, atPlayhead: boolean, cursorOnEvent: boolean, muted: boolean): number {
    let colour;
    if (muted)
      colour = this.colours().channelMuted;
    else if (cursorOnEvent && view.cursorField === field) {
      colour = this.colours().cursorText;
    } else {
      colour = (digit === null) ? this.colours(atPlayhead).text : this.colours(atPlayhead).sample;
    }
    return this.renderPatternDigit(digit, colour, x, y);
  }

  private renderEffect(view: RenderPatternView, x: number, y: number, effectIndex: number, effect: Effect, atPlayhead: boolean, cursorOnEvent: boolean, muted: boolean): number {
    if (effect.effectCode[0] === 0 && effect.effectCode[1] === 0 && effect.effectData[0] === 0 && effect.effectData[1] === 0) {
      x += this.renderCommandField(view, x, y, effectIndex, null, atPlayhead, cursorOnEvent, 0, muted);
      x += this.renderCommandField(view, x, y, effectIndex, null, atPlayhead, cursorOnEvent, 1, muted);
      x += this.renderEffectField(view, x, y, effectIndex, null, atPlayhead, cursorOnEvent, 2, muted);
      this.renderEffectField(view, x, y, effectIndex, null, atPlayhead, cursorOnEvent, 3, muted);
    } else {
      if (effect.effectCode[0] === 0)
        x += this.renderCommandField(view, x, y, effectIndex, null, atPlayhead, cursorOnEvent, 0, muted);
      else
        x += this.renderCommandField(view, x, y, effectIndex, hexadecimal.toHex(effect.effectCode[0]), atPlayhead, cursorOnEvent, 0, muted);
      x += this.renderCommandField(view, x, y, effectIndex, hexadecimal.toHex(effect.effectCode[1]), atPlayhead, cursorOnEvent, 1, muted);
      x += this.renderEffectField(view, x, y, effectIndex, hexadecimal.toHex(effect.effectData[0]), atPlayhead, cursorOnEvent, 2, muted);
      this.renderEffectField(view, x, y, effectIndex, hexadecimal.toHex(effect.effectData[1]), atPlayhead, cursorOnEvent, 3, muted);
    }
    return this.layout.glyphWidth * (FIELDS_PER_EFFECT + 1);
  }

  private renderCommandField(view: RenderPatternView, x: number, y: number, effectIndex: number, effectParam: string | null, atPlayhead: boolean, cursorOnEvent: boolean, effectField: number, muted: boolean): number {
    const cursorField = FIRST_EFFECT_FIELD + (effectIndex * FIELDS_PER_EFFECT) + effectField;
    let colour;
    if (muted)
      colour = this.colours().channelMuted;
    else if (cursorOnEvent && view.cursorField === cursorField)
      colour = this.colours().cursorText;
    else
      colour = (effectParam === null) ? this.colours(atPlayhead).text : this.colours(atPlayhead).command;
    return this.renderPatternDigit(effectParam, colour, x, y);
  }

  private renderEffectField(view: RenderPatternView, x: number, y: number, effectIndex: number, effectParam: string | null, atPlayhead: boolean, cursorOnEvent: boolean, effectField: number, muted: boolean): number {
    const cursorField = FIRST_EFFECT_FIELD + (effectIndex * FIELDS_PER_EFFECT) + effectField;
    let colour;
    if (muted)
      colour = this.colours().channelMuted;
    else if (cursorOnEvent && view.cursorField === cursorField)
      colour = this.colours().cursorText;
    else
      colour = (effectParam === null) ? this.colours(atPlayhead).text : this.colours(atPlayhead).effect;
    return this.renderPatternDigit(effectParam, colour, x, y);
  }

  private renderPatternDigit(digit: string | null, colour: string, x: number, y: number): number {
    if (digit === null) {
      const offset = this.layout.rowHeight / 2;
      const width = this.layout.glyphWidth - 2;
      this.withStrokeStyle(colour).strokePath([
        { x: x + 1, y: y + offset },
        { x: x + width, y: y + offset },
      ]);
    } else {
      this.withFillStyle(colour).renderGlyph(digit, x, y);
    }
    return this.layout.glyphWidth;
  }

  private renderFades() {
    this.withFillGradient(this.topFade)
      .fillRect(0, this.layout.trackHeaderHeight, this.layout.viewportSize.width, 10);
    this.withFillGradient(this.bottomFade)
      .fillRect(0, this.layout.viewportSize.height - this.layout.trackFooterHeight - 10, this.layout.viewportSize.width, 10);
  }

  private colours(atPlayhead: boolean = false): Colours {
    return atPlayhead ? this.coloursAtPlayhead : this.coloursOffPlayhead;
  }

  private withFont(font: string): PatternRenderer {
    this.ctx.font = font;
    return this;
  }

  private withFillStyle(fillStyle: string): PatternRenderer {
    this.ctx.fillStyle = fillStyle;
    return this;
  }

  private withFillGradient(gradient: CanvasGradient): PatternRenderer {
    this.ctx.fillStyle = gradient;
    return this;
  }

  private withStrokeStyle(strokeStyle: string): PatternRenderer {
    this.ctx.strokeStyle = strokeStyle;
    return this;
  }

  private withLineWidth(lineWidth: number): PatternRenderer {
    this.ctx.lineWidth = lineWidth;
    return this;
  }

  private fillRect(x: number, y: number, width: number, height: number): PatternRenderer {
    this.ctx.fillRect(x, y, width, height);
    return this;
  }

  private strokeRect(x: number, y: number, width: number, height: number): PatternRenderer {
    this.ctx.strokeRect(x, y, width, height);
    return this;
  }

  private strokePath(points: { x: number, y: number }[]): PatternRenderer {
    this.ctx.beginPath();
    this.ctx.moveTo(points[0].x + 0.5, points[0].y + 0.5);
    for (let i = 1; i < points.length; i++) {
      this.ctx.lineTo(points[i].x + 0.5, points[i].y + 0.5);
    }
    this.ctx.closePath();
    this.ctx.stroke();
    return this;
  }

  private fillCircle(x: number, y: number, radius: number): PatternRenderer {
    this.ctx.beginPath();
    this.ctx.arc(x, y, radius, 0, FULL_CIRCLE);
    this.ctx.fill();
    return this;
  }

  private renderGlyph(glyph: string, x: number, y: number): PatternRenderer {
    this.ctx.fillText(glyph, x, y + 1 + this.glyphOffsetY);
    return this;
  }

  private renderError(err: any) {
    const cols = this.viewportSize.width / this.layout.glyphWidth;
    const rows = this.viewportSize.height / this.layout.rowHeight;
    if (err instanceof Error) {
      const stack = (err.stack || "").split("\n");
      const longestLine = [...stack, err.message].reduce((a, b) => a.length > b.length ? a : b);
      const textWidth = Math.min(longestLine.length, cols - 2);
      const textHeight = Math.min(stack.length + 3, rows - 2);
      const boxWidth = (textWidth) * this.layout.glyphWidth;
      const boxHeight = (textHeight + 2) * this.layout.rowHeight;
      const boxX = (this.viewportSize.width - boxWidth) / 2;
      const boxY = (this.viewportSize.height - boxHeight) / 2;
      this.withFillStyle("rgba(0,0,0,0.5)").fillRect(boxX, boxY, boxWidth, boxHeight);
      this.withStrokeStyle("red").withLineWidth(4).strokeRect(boxX, boxY, boxWidth, boxHeight);
      this.withFillStyle("red").renderGlyph("Guru Meditation", boxX + ((textWidth - 15) / 2) * this.layout.glyphWidth, boxY + this.layout.rowHeight);
      this.renderGlyph(err.message.substring(0, textWidth), boxX + this.layout.glyphWidth, boxY + this.layout.rowHeight * 3);
      stack.forEach((line, i) =>
        this.renderGlyph(("  at " + line).substring(0, textWidth), boxX, boxY + (i + 4) * this.layout.rowHeight));
    } else {
      this.withFillStyle("red").renderGlyph(err as string, 0, this.layout.rowHeight);
    }
  }
}
