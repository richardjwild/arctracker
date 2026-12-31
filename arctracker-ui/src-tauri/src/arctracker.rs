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

use crate::ffi;
use crate::ffi::{ArctrackerInitResult, UiInterpolationType, UiVolumeMappingType, AUDIO_DEVICE_NAME_LEN, HOST_API_NAME_LEN, MIDI_DEVICE_NAME_LEN};
use serde::{Deserialize, Serialize};
use std::ffi::{c_char, c_int, CStr, CString};

pub struct Arctracker {
    handle: *mut ffi::ArctrackerHandle,
}

pub struct ArctrackerMidi {
    handle: *mut ffi::MidiHandle,
}

unsafe impl Send for ArctrackerMidi {}

#[derive(Serialize)]
#[serde(rename_all = "camelCase")]
pub struct AudioDeviceInfo {
    pub device_index: i32,
    pub name: String,
    pub host_api_name: String,
}

impl From<ffi::AudioDeviceInfo> for AudioDeviceInfo {
    fn from(audio_device_info: ffi::AudioDeviceInfo) -> Self {
        Self {
            device_index: audio_device_info.device_index as i32,
            name: c_string_to_rust(&audio_device_info.name),
            host_api_name: c_string_to_rust(&audio_device_info.host_api_name),
        }
    }
}

#[derive(Serialize)]
#[serde(rename_all = "camelCase")]
pub struct PlaybackState {
    pub running: bool,
    pub sample_rate: f64,
    pub reported_latency: f64,
}

impl From<ffi::UiPlaybackState> for PlaybackState {
    fn from(playback_state: ffi::UiPlaybackState) -> Self {
        Self {
            running: playback_state.running,
            sample_rate: playback_state.sample_rate,
            reported_latency: playback_state.reported_latency,
        }
    }
}

#[derive(Serialize)]
#[serde(rename_all = "camelCase")]
pub struct MidiDeviceInfo {
    pub name: String,
}

impl From<ffi::MidiDeviceInfo> for MidiDeviceInfo {
    fn from(midi_device_info: ffi::MidiDeviceInfo) -> Self {
        Self {
            name: c_string_to_rust(&midi_device_info.name),
        }
    }
}

#[derive(Serialize, Deserialize)]
#[serde(rename_all = "camelCase")]
pub struct NewModuleParams {
    pub num_tracks: i32,
    pub default_pattern_length: i32,
    pub lines_per_beat: i32,
    pub beats_per_minute: i32,
    pub author: String,
}

pub fn default_module_params() -> NewModuleParams {
    NewModuleParams {
        num_tracks: 8,
        default_pattern_length: 64,
        lines_per_beat: 0,
        beats_per_minute: 0,
        author: "".to_string(),
    }
}

#[derive(Serialize, Deserialize)]
#[serde(rename_all = "UPPERCASE")]
pub enum FormatType {
    ARCTM = 0,
    MUSX = 1,
    DSKT = 2,
    MOD = 3,
}

#[derive(Serialize)]
#[serde(rename_all = "camelCase")]
pub enum PlayerEventType {
    PlayerError = 0,
    UserMidiNoteOn = 1,
}

impl From<ffi::PlayerEventType> for PlayerEventType {
    fn from(event_type: ffi::PlayerEventType) -> Self {
        match event_type {
            ffi::PlayerEventType::PlayerError => PlayerEventType::PlayerError,
            ffi::PlayerEventType::UserMidiNoteOn => PlayerEventType::UserMidiNoteOn,
        }
    }
}

#[derive(Serialize)]
#[serde(tag = "eventType", content = "data")]
pub enum PlayerEvent {
    PlayerError { error_message: String },
    UserMidiNoteOn { midi_note: i32 },
}

impl From<ffi::PlayerEvent> for PlayerEvent {
    fn from(event: ffi::PlayerEvent) -> Self {
        unsafe {
            match event.event_type {
                ffi::PlayerEventType::PlayerError => Self::PlayerError {
                    error_message: c_string_to_rust(&event.data.player_error.error_message),
                },

                ffi::PlayerEventType::UserMidiNoteOn => Self::UserMidiNoteOn {
                    midi_note: event.data.midi_note.midi_note,
                },
            }
        }
    }
}

unsafe impl Send for Arctracker {}

pub enum PlayerCommandType {
    TogglePlay = 0,
    Seek = 1,
    MidiNoteOn = 2,
    MidiNoteOff = 3,
    KeyboardNoteOn = 4,
    KeyboardNoteOff = 5,
    ToggleLoop = 6,
}

pub struct PlayerCommand {
    pub cmd_type: PlayerCommandType,
    pub new_sequence_pos: i32,
    pub new_pattern_pos: i32,
    pub track: i32,
    pub note: i32,
    pub sample_no: i32,
}

#[derive(Serialize)]
#[serde(rename_all = "camelCase")]
pub struct Sample {
    pub sample_index: i32,
    pub sample_length: i32,
    pub sample_rate: f32,
    pub base_note: i32,
    pub fine_tuning: i32,
}

#[derive(Serialize)]
#[serde(rename_all = "camelCase")]
pub struct SampleSlice {
    pub id: i32,
    pub offset: i32,
    pub length: i32,
}

#[derive(Serialize)]
#[serde(rename_all = "camelCase")]
pub struct Instrument {
    pub assigned: bool,
    pub(crate) name: String,
    pub default_volume: i32,
    pub transpose: i32,
    pub repeats: bool,
    pub repeat_start: i32,
    pub repeat_end: i32,
    pub sample: Sample,
    pub sample_slices: Vec<SampleSlice>,
}

#[derive(Serialize, Deserialize)]
#[serde(rename_all = "camelCase")]
pub struct InstrumentUpdate {
    pub assigned: bool,
    pub(crate) name: String,
    pub default_volume: i32,
    pub base_note: i32,
    pub fine_tuning: i32,
    pub transpose: i32,
    pub sample_index: i32,
    pub repeats: bool,
    pub repeat_start: i32,
    pub repeat_end: i32,
}

#[derive(Serialize, Deserialize)]
#[serde(rename_all = "UPPERCASE")]
pub enum InterpolationType {
    Arctracker,
    Archimedes,
}

impl From<ffi::UiInterpolationType> for InterpolationType {
    fn from(value: ffi::UiInterpolationType) -> Self {
        match value {
            ffi::UiInterpolationType::ARCTRACKER => InterpolationType::Arctracker,
            ffi::UiInterpolationType::ARCHIMEDES => InterpolationType::Archimedes,
        }
    }
}

#[derive(Serialize, Deserialize)]
#[serde(rename_all = "UPPERCASE")]
pub enum VolumeMappingType {
    ARCHIMEDES = 0,
    AMIGA = 1,
}

impl From<ffi::UiVolumeMappingType> for VolumeMappingType {
    fn from(value: ffi::UiVolumeMappingType) -> Self {
        match value {
            ffi::UiVolumeMappingType::AMIGA => VolumeMappingType::AMIGA,
            ffi::UiVolumeMappingType::ARCHIMEDES => VolumeMappingType::ARCHIMEDES,
        }
    }
}

#[derive(Serialize)]
#[serde(rename_all = "camelCase")]
pub struct Module {
    pub(crate) name: String,
    pub(crate) author: String,
    pub num_tracks: i32,
    pub tune_length: i32,
    pub master_gain: f32,
    pub default_pattern_length: u16,
    pub lines_per_beat: i32,
    pub beats_per_minute: i32,
    pub num_patterns: i32,
    pub pattern_lengths: Vec<i32>,
    pub instruments: Vec<Instrument>,
    pub interpolation_type: InterpolationType,
    pub volume_mapping: VolumeMappingType,
    pub relative_pitch_bend: bool,
}

#[derive(Serialize, Deserialize, Clone, Debug)]
#[serde(rename_all = "camelCase")]
pub struct Effect {
    pub effect_code: [i32; 2],
    pub effect_data: [i32; 2],
}

#[derive(Serialize, Deserialize, Clone, Debug)]
#[serde(rename_all = "camelCase")]
pub struct PatternEvent {
    pub note: i32,
    pub sample_no: i32,
    pub effects: Vec<Effect>,
}

#[derive(Serialize, Clone, Debug)]
#[serde(rename_all = "camelCase")]
pub struct PatternLine {
    pub row: i32,
    pub events: Vec<[u32; 3]>,
}

impl From<ffi::UiEffect> for Effect {
    fn from(effect: ffi::UiEffect) -> Self {
        Self {
            effect_code: effect.effect_code,
            effect_data: effect.effect_data,
        }
    }
}

impl TryFrom<Effect> for ffi::UiEffect {
    type Error = String;
    fn try_from(effect: Effect) -> Result<Self, Self::Error> {
        Ok(Self {
            effect_code: effect.effect_code,
            effect_data: effect.effect_data,
        })
    }
}

impl From<ffi::UiPatternEvent> for PatternEvent {
    fn from(event: ffi::UiPatternEvent) -> Self {
        Self {
            note: event.note,
            sample_no: event.sample_no,
            effects: event.effects.into_iter().map(Effect::from).collect(),
        }
    }
}

impl TryFrom<PatternEvent> for ffi::UiPatternEvent {
    type Error = String;
    fn try_from(event: PatternEvent) -> Result<Self, Self::Error> {
        let effects: Vec<ffi::UiEffect> = event
            .effects
            .into_iter()
            .map(ffi::UiEffect::try_from)
            .collect::<Result<Vec<_>, _>>()?;
        let effects: [ffi::UiEffect; 4] = effects
            .try_into()
            .map_err(|_| "PatternEvent must contain exactly 4 effects".to_string())?;
        Ok(Self {
            note: event.note,
            sample_no: event.sample_no,
            effects,
        })
    }
}

#[derive(Serialize)]
#[serde(rename_all = "camelCase")]
pub struct UiPlayerSnapshot {
    pub playing: bool,
    pub playback_available: bool,
    pub looping: bool,
    pub current_bpm: i32,
    pub sequence_pos: i32,
    pub pattern_index: i32,
    pub pattern_no: i32,
    pub pattern_length: i32,
    pub tracks: Vec<UiTrackState>,
    pub new_pattern: Option<Vec<PatternLine>>,
}

#[derive(Serialize)]
#[serde(rename_all = "camelCase")]
pub struct UiTrackState {
    pub muted: bool,
    pub panning: i32,
    pub effects_displayed: i32,
}

#[derive(Serialize)]
#[serde(rename_all = "camelCase")]
pub struct UiPeakLevels {
    pub left: f32,
    pub right: f32,
}

#[derive(Serialize, Clone, Debug)]
#[serde(rename_all = "camelCase")]
pub struct UiExportState {
    pub running: bool,
    pub percent_complete: i32,
    pub failed: bool,
    pub error_message: String,
}

#[derive(Debug)]
pub struct ArctrackerError {
    pub message: String,
}

fn c_string_to_rust(buffer: &[c_char]) -> String {
    unsafe {
        CStr::from_ptr(buffer.as_ptr())
            .to_string_lossy()
            .into_owned()
    }
}

fn rust_string_to_c_buffer(s: &str, buffer: &mut [c_char]) {
    buffer.fill(0);
    for (dst, src) in buffer.iter_mut().zip(s.bytes()) {
        *dst = src as c_char;
    }
}

pub struct ArctrackerInit {
    pub tracker: Arctracker,
    pub midi: Option<ArctrackerMidi>,
}

pub fn initialise() -> Result<ArctrackerInit, String> {
    let mut handles = std::mem::MaybeUninit::<ArctrackerInitResult>::uninit();
    let result = unsafe { ffi::arctracker_init(handles.as_mut_ptr()) };
    if !result.success {
        return Err(c_string_to_rust(&result.error_message));
    }
    let handles = unsafe { handles.assume_init() };
    let tracker = Arctracker {
        handle: handles.arctracker_handle,
    };
    let midi = if handles.midi_handle.is_null() {
        None
    } else {
        Some(ArctrackerMidi {
            handle: handles.midi_handle,
        })
    };
    Ok(ArctrackerInit { tracker, midi })
}

impl Arctracker {
    pub fn from_handle(handle: *mut ffi::ArctrackerHandle) -> Self {
        Self { handle }
    }

    pub fn get_available_outputs(&mut self) -> Result<Vec<AudioDeviceInfo>, String> {
        let mut output_count = std::mem::MaybeUninit::<c_int>::uninit();
        let result = unsafe {
            ffi::arctracker_get_available_output_count(
                self.handle,
                output_count.as_mut_ptr()
            )
        };
        if !result.success {
            return Err(c_string_to_rust(&result.error_message));
        }
        let output_count = unsafe { output_count.assume_init() };
        if output_count < 0 {
            return Err("Invalid number of available outputs".to_string());
        }
        let empty_device = ffi::AudioDeviceInfo {
            device_index: 0,
            name: [0; AUDIO_DEVICE_NAME_LEN],
            host_api_name: [0; HOST_API_NAME_LEN],
        };
        let mut devices = vec![empty_device; output_count as usize];
        if output_count > 0 {
            let result = unsafe {
                ffi::arctracker_get_available_outputs(
                    self.handle,
                    devices.as_mut_ptr(),
                    output_count,
                )
            };
            if !result.success {
                return Err(c_string_to_rust(&result.error_message));
            }
        }
        Ok(devices.into_iter().map(AudioDeviceInfo::from).collect())
    }

    pub fn use_output(
        &mut self,
        device_index: i32,
        name: &str,
        host_api_name: &str,
        sample_rate: Option<u32>,
    ) -> Result<(), String> {
        let c_name = CString::new(name).map_err(|_| "Invalid device name".to_string())?;
        let c_host_api_name =
            CString::new(host_api_name).map_err(|_| "Invalid device name".to_string())?;
        let result = unsafe {
            ffi::arctracker_use_output(
                self.handle,
                device_index,
                c_name.as_ptr(),
                c_host_api_name.as_ptr(),
                sample_rate.unwrap_or(0),
            )
        };
        if !result.success {
            return Err(c_string_to_rust(&result.error_message));
        }
        Ok(())
    }

    pub fn get_playback_state(&mut self) -> Result<PlaybackState, String> {
        let mut playback_state = std::mem::MaybeUninit::<ffi::UiPlaybackState>::uninit();
        let result =
            unsafe { ffi::arctracker_get_playback_state(self.handle, playback_state.as_mut_ptr()) };
        if !result.success {
            return Err(c_string_to_rust(&result.error_message));
        }
        let playback_state = unsafe { playback_state.assume_init() };
        Ok(PlaybackState::from(playback_state))
    }

    pub fn use_default_output(&mut self, sample_rate: Option<u32>) -> Result<(), String> {
        let result =
            unsafe { ffi::arctracker_use_default_output(self.handle, sample_rate.unwrap_or(0)) };
        if !result.success {
            return Err(c_string_to_rust(&result.error_message));
        }
        Ok(())
    }

    pub fn current_module(&mut self) -> Result<Module, String> {
        let mut module = std::mem::MaybeUninit::<ffi::UiModuleInfo>::uninit();
        let result =
            unsafe { ffi::arctracker_get_current_module(self.handle, module.as_mut_ptr()) };
        if !result.success {
            return Err(c_string_to_rust(&result.error_message));
        }
        let module = unsafe { module.assume_init() };
        let mut instruments = Vec::with_capacity(256);
        let mut last_assigned_slot: Option<u8> = None;
        for slot in 0..=u8::MAX {
            let instrument = self
                .get_instrument(slot)
                .map_err(|e| format!("Failed to get instrument: {}", e.message))?;
            if instrument.assigned {
                last_assigned_slot = Some(slot);
            }
            instruments.push(instrument);
        }
        if let Some(slot) = last_assigned_slot {
            instruments.truncate(slot as usize + 1);
        } else {
            instruments.clear();
        }
        let pattern_lengths = self
            .get_pattern_lengths(module.num_patterns)
            .map_err(|e| format!("Failed to get pattern lengths: {}", e.message))?;
        Ok(Module {
            name: c_string_to_rust(&module.name),
            author: c_string_to_rust(&module.author),
            num_tracks: module.num_tracks,
            tune_length: module.tune_length,
            master_gain: module.master_gain,
            default_pattern_length: module.default_pattern_length as u16,
            lines_per_beat: module.lines_per_beat,
            beats_per_minute: module.initial_bpm,
            num_patterns: module.num_patterns,
            pattern_lengths,
            instruments,
            interpolation_type: InterpolationType::from(module.interpolation_type),
            volume_mapping: VolumeMappingType::from(module.volume_mapping_type),
            relative_pitch_bend: module.relative_pitch_bend,
        })
    }

    fn get_pattern_lengths(&mut self, num_patterns: i32) -> Result<Vec<i32>, ArctrackerError> {
        if num_patterns <= 0 {
            return Err(ArctrackerError {
                message: "Invalid number of patterns".to_string(),
            });
        }
        let mut pattern_lengths = vec![0 as c_int; num_patterns as usize];
        let result = unsafe {
            ffi::arctracker_get_pattern_lengths(
                self.handle,
                pattern_lengths.as_mut_ptr(),
                num_patterns,
            )
        };
        if !result.success {
            return Err(ArctrackerError {
                message: c_string_to_rust(&result.error_message),
            });
        }
        Ok(pattern_lengths.into_iter().map(|x| x as i32).collect())
    }

    pub fn load_module_with_info(&mut self, path: &str) -> Result<Module, String> {
        let c_filename = CString::new(path).map_err(|_| "Invalid filename")?;
        let mut module = std::mem::MaybeUninit::<ffi::UiModuleInfo>::uninit();
        let result = unsafe {
            ffi::arctracker_module_load(self.handle, c_filename.as_ptr(), module.as_mut_ptr())
        };
        if !result.success {
            return Err(c_string_to_rust(&result.error_message));
        }
        let module = unsafe { module.assume_init() };
        let mut instruments = Vec::with_capacity(256);
        let mut last_assigned_slot: Option<u8> = None;
        for slot in 0..=u8::MAX {
            let instrument = self
                .get_instrument(slot)
                .map_err(|e| format!("Failed to get instrument: {}", e.message))?;
            if instrument.assigned {
                last_assigned_slot = Some(slot);
            }
            instruments.push(instrument);
        }
        if let Some(slot) = last_assigned_slot {
            instruments.truncate(slot as usize + 1);
        } else {
            instruments.clear();
        }
        let pattern_lengths = self
            .get_pattern_lengths(module.num_patterns)
            .map_err(|e| format!("Failed to get pattern lengths: {}", e.message))?;
        Ok(Module {
            name: c_string_to_rust(&module.name),
            author: c_string_to_rust(&module.author),
            num_tracks: module.num_tracks,
            tune_length: module.tune_length,
            master_gain: module.master_gain,
            default_pattern_length: module.default_pattern_length as u16,
            lines_per_beat: module.lines_per_beat,
            beats_per_minute: module.initial_bpm,
            num_patterns: module.num_patterns,
            pattern_lengths,
            instruments,
            interpolation_type: InterpolationType::from(module.interpolation_type),
            volume_mapping: VolumeMappingType::from(module.volume_mapping_type),
            relative_pitch_bend: module.relative_pitch_bend,
        })
    }

    pub fn save_module(&mut self, path: &str, format: FormatType) -> Result<(), String> {
        let c_filename = CString::new(path).map_err(|_| "Invalid filename")?;
        let result =
            unsafe { ffi::arctracker_module_save(self.handle, c_filename.as_ptr(), ffi::FormatType::from(format)) };
        if !result.success {
            return Err(c_string_to_rust(&result.error_message));
        }
        Ok(())
    }

    pub fn get_pattern(
        &mut self,
        pattern_no: i32,
        num_rows: i32,
        num_tracks: i32,
    ) -> Result<Vec<PatternLine>, String> {
        let len = (num_rows * num_tracks) as usize;
        let empty_effect = ffi::UiEffect {
            effect_code: [0, 0],
            effect_data: [0, 0],
        };
        let empty_event = ffi::UiPatternEvent {
            note: 0,
            sample_no: 0,
            effects: [empty_effect; 4],
        };
        let mut ffi_events = vec![empty_event; len];
        let result = unsafe {
            ffi::arctracker_get_pattern(
                self.handle,
                pattern_no,
                ffi_events.as_mut_ptr(),
                num_rows,
                num_tracks,
            )
        };
        if !result.success {
            return Err(c_string_to_rust(&result.error_message));
        }
        Ok(ffi_events
            .chunks(num_tracks as usize)
            .enumerate()
            .map(|(row, line)| PatternLine {
                row: row as i32,
                events: line.iter().copied().map(|e| Self::pack_event(e)).collect(),
            })
            .collect())
    }

    fn pack_event(event: ffi::UiPatternEvent) -> [u32; 3] {
        let note_and_instrument: u32 =
            ((event.note as u32) & 0xff) << 16 | ((event.sample_no as u32) & 0xff) << 24;
        let mut effect_code: u32 = 0;
        let mut effect_data: u32 = 0;
        for effect in 0..4 {
            let shift = effect * 8;
            effect_code |= ((event.effects[effect].effect_code[1] as u32) & 0xf) << shift;
            effect_code |= ((event.effects[effect].effect_code[0] as u32) & 0xf) << (shift + 4);
            effect_data |= ((event.effects[effect].effect_data[1] as u32) & 0xf) << shift;
            effect_data |= ((event.effects[effect].effect_data[0] as u32) & 0xf) << (shift + 4);
        }
        [note_and_instrument, effect_code, effect_data]
    }

    pub fn create_module(&mut self, params: NewModuleParams) -> Result<Module, ArctrackerError> {
        let mut module_info = std::mem::MaybeUninit::<ffi::UiModuleInfo>::uninit();
        let author = CString::new(params.author).unwrap();
        let params = ffi::NewModuleParams {
            num_tracks: params.num_tracks,
            default_pattern_length: params.default_pattern_length,
            lines_per_beat: params.lines_per_beat,
            beats_per_minute: params.beats_per_minute,
            author: author.as_ptr(),
        };
        let result =
            unsafe { ffi::arctracker_module_create(self.handle, params, module_info.as_mut_ptr()) };
        if !result.success {
            return Err(ArctrackerError {
                message: c_string_to_rust(&result.error_message),
            });
        }
        let module_info = unsafe { module_info.assume_init() };
        let pattern_lengths = self
            .get_pattern_lengths(module_info.num_patterns)
            .map_err(|e| e)?;
        Ok(Module {
            name: c_string_to_rust(&module_info.name),
            author: c_string_to_rust(&module_info.author),
            num_tracks: module_info.num_tracks,
            tune_length: module_info.tune_length,
            master_gain: module_info.master_gain,
            default_pattern_length: module_info.default_pattern_length as u16,
            lines_per_beat: module_info.lines_per_beat,
            beats_per_minute: module_info.initial_bpm,
            num_patterns: module_info.num_patterns,
            pattern_lengths,
            instruments: Vec::new(),
            interpolation_type: InterpolationType::from(module_info.interpolation_type),
            volume_mapping: VolumeMappingType::from(module_info.volume_mapping_type),
            relative_pitch_bend: module_info.relative_pitch_bend,
        })
    }

    fn get_instrument(&mut self, instrument_no: u8) -> Result<Instrument, ArctrackerError> {
        let mut instrument = std::mem::MaybeUninit::<ffi::UiInstrumentInfo>::uninit();
        let result = unsafe {
            ffi::arctracker_get_instrument_info(self.handle, instrument_no, instrument.as_mut_ptr())
        };
        if !result.success {
            return Err(ArctrackerError {
                message: c_string_to_rust(&result.error_message),
            });
        }
        let instrument = unsafe { instrument.assume_init() };
        let mut sample_slices: Vec<SampleSlice> = Vec::new();
        for i in 0..256 {
            if instrument.sample_slices[i].length > 0 {
                sample_slices.push(SampleSlice {
                    id: i as i32,
                    offset: instrument.sample_slices[i].offset,
                    length: instrument.sample_slices[i].length,
                })
            }
        }
        Ok(Instrument {
            assigned: instrument.assigned,
            name: c_string_to_rust(&instrument.name),
            default_volume: instrument.default_volume,
            transpose: instrument.transpose,
            repeats: instrument.repeats,
            repeat_start: instrument.repeat_start,
            repeat_end: instrument.repeat_end,
            sample: Sample {
                sample_index: instrument.sample_info.sample_index,
                sample_length: instrument.sample_info.sample_length,
                sample_rate: instrument.sample_info.sample_rate,
                base_note: instrument.sample_info.base_note,
                fine_tuning: instrument.sample_info.fine_tuning,
            },
            sample_slices,
        })
    }

    pub fn start(&mut self) -> Result<(), ArctrackerError> {
        let result = unsafe { ffi::arctracker_player_start(self.handle) };
        if result.success {
            Ok(())
        } else {
            Err(ArctrackerError {
                message: c_string_to_rust(&result.error_message),
            })
        }
    }

    pub fn shutdown(&mut self) -> Result<(), ArctrackerError> {
        let result = unsafe { ffi::arctracker_player_shutdown(self.handle) };
        if result.success {
            Ok(())
        } else {
            Err(ArctrackerError {
                message: c_string_to_rust(&result.error_message),
            })
        }
    }

    pub fn get_player_snapshot(
        &mut self,
        displayed_pattern_no: Option<u32>,
        num_tracks: i32,
    ) -> Result<UiPlayerSnapshot, String> {
        let mut transport_state = std::mem::MaybeUninit::<ffi::UiTransportState>::uninit();
        let result = unsafe {
            ffi::arctracker_get_transport_state(self.handle, transport_state.as_mut_ptr())
        };
        if !result.success {
            return Err(c_string_to_rust(&result.error_message));
        }
        let transport_state = unsafe { transport_state.assume_init() };
        let new_pattern = if displayed_pattern_no == Some(transport_state.pattern_no as u32) {
            None
        } else {
            Some(self.get_pattern(
                transport_state.pattern_no,
                transport_state.pattern_length,
                num_tracks,
            )?)
        };
        let mut tracks = Vec::new();
        for track in 0..num_tracks {
            let mut track_state = std::mem::MaybeUninit::<ffi::UiTrackState>::uninit();
            let result = unsafe {
                ffi::arctracker_get_track_state(self.handle, track, track_state.as_mut_ptr())
            };
            if !result.success {
                return Err(c_string_to_rust(&result.error_message));
            }
            let track_state = unsafe { track_state.assume_init() };
            tracks.push(UiTrackState {
                muted: track_state.muted,
                panning: track_state.panning,
                effects_displayed: track_state.effects_displayed,
            })
        }
        Ok(UiPlayerSnapshot {
            playing: transport_state.playing,
            playback_available: transport_state.playback_available,
            looping: transport_state.looping,
            current_bpm: transport_state.current_bpm,
            sequence_pos: transport_state.sequence_pos,
            pattern_index: transport_state.pattern_index,
            pattern_no: transport_state.pattern_no,
            pattern_length: transport_state.pattern_length,
            tracks,
            new_pattern,
        })
    }

    pub fn get_and_reset_peak_levels(&mut self) -> Result<UiPeakLevels, String> {
        let mut peak_levels = std::mem::MaybeUninit::<ffi::UiPeakLevels>::uninit();
        let result = unsafe {
            ffi::arctracker_get_and_reset_peak_levels(self.handle, peak_levels.as_mut_ptr())
        };
        if !result.success {
            return Err(c_string_to_rust(&result.error_message));
        }
        let peak_levels = unsafe { peak_levels.assume_init() };
        Ok(UiPeakLevels {
            left: peak_levels.left,
            right: peak_levels.right,
        })
    }

    pub fn poll_playback_events(&mut self) -> Result<Vec<PlayerEvent>, String> {
        let mut events = Vec::new();
        while let Some(event) = self.poll_playback_event()? {
            events.push(event);
        }
        Ok(events)
    }

    fn poll_playback_event(&mut self) -> Result<Option<PlayerEvent>, String> {
        let mut event_found = std::mem::MaybeUninit::<bool>::uninit();
        let mut event = std::mem::MaybeUninit::<ffi::PlayerEvent>::uninit();
        let result = unsafe {
            ffi::arctracker_poll_playback_event(self.handle, event_found.as_mut_ptr(), event.as_mut_ptr())
        };
        if !result.success {
            return Err(c_string_to_rust(&result.error_message));
        }
        let event_found = unsafe { event_found.assume_init() };
        if !event_found {
            return Ok(None);
        }
        let event = unsafe { event.assume_init() };
        Ok(Some(event.into()))
    }

    pub fn poll_export_events(&mut self) -> Result<Vec<PlayerEvent>, String> {
        let mut events = Vec::new();
        while let Some(event) = self.poll_export_event()? {
            events.push(event);
        }
        Ok(events)
    }

    fn poll_export_event(&mut self) -> Result<Option<PlayerEvent>, String> {
        let mut event_found = std::mem::MaybeUninit::<bool>::uninit();
        let mut event = std::mem::MaybeUninit::<ffi::PlayerEvent>::uninit();
        let result = unsafe {
            ffi::arctracker_poll_export_event(self.handle, event_found.as_mut_ptr(), event.as_mut_ptr())
        };
        if !result.success {
            return Err(c_string_to_rust(&result.error_message));
        }
        let event_found = unsafe { event_found.assume_init() };
        if !event_found {
            return Ok(None);
        }
        let event = unsafe { event.assume_init() };
        Ok(unsafe {
            Some(PlayerEvent::PlayerError {
                error_message: c_string_to_rust(&event.data.player_error.error_message),
            })
        })
    }

    pub fn toggle_play(&mut self) -> Result<(), String> {
        let command = ffi::PlayerCommand {
            cmd_type: ffi::PlayerCommandType::TogglePlay,
            data: ffi::PlayerCommandData {
                no_data_command: ffi::NoDataCommand { unused: 0 },
            },
        };
        self.player_command(command)
    }

    pub fn toggle_loop(&mut self) -> Result<(), String> {
        let command = ffi::PlayerCommand {
            cmd_type: ffi::PlayerCommandType::ToggleLoop,
            data: ffi::PlayerCommandData {
                no_data_command: ffi::NoDataCommand { unused: 0 },
            },
        };
        self.player_command(command)
    }

    pub fn seek(&mut self, new_sequence_pos: i32, new_pattern_pos: i32) -> Result<(), String> {
        let command = ffi::PlayerCommand {
            cmd_type: ffi::PlayerCommandType::Seek,
            data: ffi::PlayerCommandData {
                seek: ffi::SeekCommand {
                    new_sequence_pos,
                    new_pattern_pos,
                },
            },
        };
        self.player_command(command)
    }

    pub fn set_master_gain(&mut self, master_gain: f32) -> Result<(), String> {
        let command = ffi::PlayerCommand {
            cmd_type: ffi::PlayerCommandType::SetMasterGain,
            data: ffi::PlayerCommandData {
                master_gain: ffi::MasterGainCommand { master_gain },
            },
        };
        self.player_command(command)
    }

    pub fn toggle_track_mute(&mut self, track: i32) -> Result<(), String> {
        let result = unsafe {
            ffi::arctracker_toggle_mute_state(self.handle, track)
        };
        if !result.success {
            return Err(c_string_to_rust(&result.error_message));
        }
        let command = ffi::PlayerCommand {
            cmd_type: ffi::PlayerCommandType::TrackMuteStateChanged,
            data: ffi::PlayerCommandData {
                track_mute: ffi::TrackMuteCommand { track },
            },
        };
        self.player_command(command)
    }

    pub fn silence_all_audio(&mut self) -> Result<(), String> {
        let command = ffi::PlayerCommand {
            cmd_type: ffi::PlayerCommandType::SilenceAllAudio,
            data: ffi::PlayerCommandData {
                no_data_command: ffi::NoDataCommand { unused: 0 },
            },
        };
        self.player_command(command)
    }

    fn player_command(&mut self, command: ffi::PlayerCommand) -> Result<(), String> {
        let result = unsafe {
            ffi::arctracker_player_cmd(self.handle, &command)
        };
        if !result.success {
            return Err(c_string_to_rust(&result.error_message));
        }
        Ok(())
    }

    pub fn set_effects_displayed(&mut self, track: i32, effects_displayed: i32) -> Result<(), String> {
        let result = unsafe {
            ffi::arctracker_set_effects_displayed(self.handle, track, effects_displayed)
        };
        if !result.success {
            return Err(c_string_to_rust(&result.error_message));
        }
        Ok(())
    }

    pub fn export_audio(&mut self, path: &str, sample_rate: i32) -> Result<(), ArctrackerError> {
        let c_filename = CString::new(path).unwrap();
        let result = unsafe { ffi::arctracker_export_audio(self.handle, c_filename.as_ptr(), sample_rate) };
        if result.success {
            Ok(())
        } else {
            Err(ArctrackerError {
                message: c_string_to_rust(&result.error_message),
            })
        }
    }

    pub fn export_sample(&mut self, instrument_no: i32, path: &str) -> Result<(), ArctrackerError> {
        let c_filename = CString::new(path).unwrap();
        let result = unsafe {
            ffi::arctracker_export_sample(self.handle, instrument_no, c_filename.as_ptr())
        };
        if result.success {
            Ok(())
        } else {
            Err(ArctrackerError {
                message: c_string_to_rust(&result.error_message),
            })
        }
    }

    pub fn get_export_state(&mut self) -> Result<UiExportState, String> {
        let mut export_state = std::mem::MaybeUninit::<ffi::UiExportState>::uninit();
        let result = unsafe {
            ffi::arctracker_get_export_state(self.handle, export_state.as_mut_ptr())
        };
        if !result.success {
            return Err(c_string_to_rust(&result.error_message));
        }
        let export_state = unsafe { export_state.assume_init() };
        Ok(UiExportState {
            running: export_state.running,
            percent_complete: export_state.percent_complete,
            failed: export_state.failed,
            error_message: c_string_to_rust(&export_state.error_message),
        })
    }

    pub fn export_cleanup(&mut self) -> Result<(), ArctrackerError> {
        let result = unsafe { ffi::arctracker_export_cleanup(self.handle) };
        if result.success {
            Ok(())
        } else {
            Err(ArctrackerError {
                message: c_string_to_rust(&result.error_message),
            })
        }
    }

    pub fn edit_get_event(
        &mut self,
        pattern_no: i32,
        pattern_index: i32,
        track: i32,
    ) -> Result<PatternEvent, ArctrackerError> {
        let mut pattern_event = std::mem::MaybeUninit::<ffi::UiPatternEvent>::uninit();
        let result = unsafe {
            ffi::arctracker_edit_get_event(
                self.handle,
                pattern_no,
                pattern_index,
                track,
                pattern_event.as_mut_ptr(),
            )
        };
        if result.success {
            let pattern_event = unsafe { pattern_event.assume_init() };
            Ok(PatternEvent::from(pattern_event))
        } else {
            Err(ArctrackerError {
                message: c_string_to_rust(&result.error_message),
            })
        }
    }

    pub fn edit_get_sequence(&mut self, sequence_len: i32) -> Result<Vec<i32>, ArctrackerError> {
        let mut sequence = vec![0 as c_int; sequence_len as usize];
        let result = unsafe {
            ffi::arctracker_edit_get_sequence(self.handle, sequence.as_mut_ptr(), sequence_len)
        };
        if !result.success {
            return Err(ArctrackerError {
                message: c_string_to_rust(&result.error_message),
            });
        }
        Ok(sequence.into_iter().map(|x| x as i32).collect())
    }

    pub fn edit_set_sequence(&mut self, new_sequence: &[i32]) -> Result<(), ArctrackerError> {
        let result = unsafe {
            ffi::arctracker_edit_set_sequence(
                self.handle,
                new_sequence.as_ptr(),
                new_sequence.len() as c_int,
            )
        };
        if !result.success {
            return Err(ArctrackerError {
                message: c_string_to_rust(&result.error_message),
            });
        }
        Ok(())
    }

    pub fn edit_set_event(
        &mut self,
        pattern_no: i32,
        pattern_index: i32,
        track: i32,
        new_event: PatternEvent,
    ) -> Result<(), ArctrackerError> {
        let mut event = ffi::UiPatternEvent::try_from(new_event)
            .map_err(|message| ArctrackerError { message })?;
        let result = unsafe {
            ffi::arctracker_edit_set_event(
                self.handle,
                pattern_no,
                pattern_index,
                track,
                &mut event,
            )
        };
        if result.success {
            Ok(())
        } else {
            Err(ArctrackerError {
                message: c_string_to_rust(&result.error_message),
            })
        }
    }

    pub fn edit_create_pattern(&mut self, pattern_length: i32) -> Result<i32, ArctrackerError> {
        let mut pattern_no = std::mem::MaybeUninit::<c_int>::uninit();
        let result = unsafe {
            ffi::arctracker_edit_create_pattern(
                self.handle,
                pattern_length,
                pattern_no.as_mut_ptr(),
            )
        };
        let pattern_no = unsafe { pattern_no.assume_init() };
        if result.success {
            Ok(pattern_no)
        } else {
            Err(ArctrackerError {
                message: c_string_to_rust(&result.error_message),
            })
        }
    }

    pub fn edit_delete_pattern(&mut self, pattern_no: i32) -> Result<(), ArctrackerError> {
        let result = unsafe { ffi::arctracker_edit_delete_pattern(self.handle, pattern_no) };
        if result.success {
            Ok(())
        } else {
            Err(ArctrackerError {
                message: c_string_to_rust(&result.error_message),
            })
        }
    }

    pub fn edit_set_pattern_length(
        &mut self,
        pattern_no: i32,
        new_length: i32,
    ) -> Result<(), ArctrackerError> {
        let result =
            unsafe { ffi::arctracker_edit_set_pattern_length(self.handle, pattern_no, new_length) };
        if result.success {
            Ok(())
        } else {
            Err(ArctrackerError {
                message: c_string_to_rust(&result.error_message),
            })
        }
    }

    pub fn edit_update_instrument(
        &mut self,
        slot: u8,
        instrument: InstrumentUpdate,
    ) -> Result<(), ArctrackerError> {
        let mut instrument_update = ffi::UiInstrumentUpdate {
            assigned: instrument.assigned,
            name: [0; 33],
            default_volume: instrument.default_volume,
            base_note: instrument.base_note,
            fine_tuning: instrument.fine_tuning,
            transpose: instrument.transpose,
            repeats: instrument.repeats,
            repeat_start: instrument.repeat_start,
            repeat_end: instrument.repeat_end,
            sample_index: instrument.sample_index,
        };
        rust_string_to_c_buffer(&instrument.name, &mut instrument_update.name);
        let result =
            unsafe { ffi::arctracker_edit_set_instrument(self.handle, slot, instrument_update) };
        if result.success {
            Ok(())
        } else {
            Err(ArctrackerError {
                message: c_string_to_rust(&result.error_message),
            })
        }
    }

    pub fn edit_load_sample(&mut self, path: &str) -> Result<Sample, ArctrackerError> {
        let c_filename = CString::new(path).map_err(|_| ArctrackerError {
            message: "Invalid filename".parse().unwrap(),
        })?;
        let mut sample_info = std::mem::MaybeUninit::<ffi::UiSampleInfo>::uninit();
        let result = unsafe {
            ffi::arctracker_edit_load_sample(
                self.handle,
                c_filename.as_ptr(),
                sample_info.as_mut_ptr(),
            )
        };
        if !result.success {
            return Err(ArctrackerError {
                message: c_string_to_rust(&result.error_message),
            });
        }
        let sample_info = unsafe { sample_info.assume_init() };
        Ok(Sample {
            sample_index: sample_info.sample_index,
            sample_length: sample_info.sample_length,
            sample_rate: sample_info.sample_rate,
            base_note: sample_info.base_note,
            fine_tuning: sample_info.fine_tuning,
        })
    }

    pub fn edit_set_module_meta_data(
        &mut self,
        name: String,
        author: String,
        default_pattern_length: u16,
        interpolation_type: InterpolationType,
        volume_mapping_type: VolumeMappingType,
        relative_pitch_bend: bool,
    ) -> Result<(), ArctrackerError> {
        let c_name = CString::new(name).map_err(|_| ArctrackerError {
            message: "Invalid module name".parse().unwrap(),
        })?;
        let c_author = CString::new(author).map_err(|_| ArctrackerError {
            message: "Invalid author".parse().unwrap(),
        })?;
        let ui_interpolation_type = match interpolation_type {
            InterpolationType::Arctracker => UiInterpolationType::ARCTRACKER,
            InterpolationType::Archimedes => UiInterpolationType::ARCHIMEDES,
        };
        let ui_volume_mapping_type = match volume_mapping_type {
            VolumeMappingType::ARCHIMEDES => UiVolumeMappingType::ARCHIMEDES,
            VolumeMappingType::AMIGA => UiVolumeMappingType::AMIGA,
        };
        let result = unsafe {
            ffi::arctracker_edit_set_module_meta_data(
                self.handle,
                c_name.as_ptr(),
                c_author.as_ptr(),
                default_pattern_length as c_int,
                ui_interpolation_type,
                ui_volume_mapping_type,
                relative_pitch_bend,
            )
        };
        if !result.success {
            return Err(ArctrackerError {
                message: c_string_to_rust(&result.error_message),
            });
        }
        Ok(())
    }

    pub fn edit_set_num_tracks(
        &mut self,
        num_tracks: i32,
        init_new_tracks: bool,
    ) -> Result<(), ArctrackerError> {
        let result = unsafe {
            ffi::arctracker_edit_set_num_tracks(self.handle, num_tracks, init_new_tracks)
        };
        if !result.success {
            return Err(ArctrackerError {
                message: c_string_to_rust(&result.error_message),
            });
        }
        Ok(())
    }

    pub fn edit_set_tempo(
        &mut self,
        lines_per_beat: u8,
        beats_per_minute: u8,
    ) -> Result<(), ArctrackerError> {
        let result = unsafe {
            ffi::arctracker_edit_set_tempo(self.handle, lines_per_beat, beats_per_minute)
        };
        if result.success {
            Ok(())
        } else {
            Err(ArctrackerError {
                message: c_string_to_rust(&result.error_message),
            })
        }
    }

    pub fn edit_set_panning(&mut self, track: u8, panning: u8) -> Result<(), ArctrackerError> {
        let result = unsafe { ffi::arctracker_edit_set_panning(self.handle, track, panning) };
        if result.success {
            Ok(())
        } else {
            Err(ArctrackerError {
                message: c_string_to_rust(&result.error_message),
            })
        }
    }

    pub fn destroy(&mut self) {
        if !self.handle.is_null() {
            unsafe {
                ffi::arctracker_destroy(self.handle);
            }
            self.handle = std::ptr::null_mut();
        }
    }
}

impl Drop for Arctracker {
    fn drop(&mut self) {
        self.destroy();
    }
}

impl ArctrackerMidi {
    pub fn from_handle(handle: *mut ffi::MidiHandle) -> Self {
        Self { handle }
    }

    pub fn destroy(&mut self) {
        if !self.handle.is_null() {
            unsafe {
                ffi::arctracker_midi_destroy(self.handle);
            }
            self.handle = std::ptr::null_mut();
        }
    }

    pub fn get_available_midi_devices(&mut self) -> Result<Vec<MidiDeviceInfo>, String> {
        let mut device_count = std::mem::MaybeUninit::<c_int>::uninit();
        let result = unsafe {
            ffi::arctracker_get_available_midi_count(
                self.handle,
                device_count.as_mut_ptr())
        };
        if !result.success {
            return Err(c_string_to_rust(&result.error_message));
        }
        let device_count = unsafe { device_count.assume_init() };
        if device_count < 0 {
            return Err("Invalid number of available devices".to_string());
        }
        let empty_device = ffi::MidiDeviceInfo {
            name: [0; MIDI_DEVICE_NAME_LEN],
        };
        let mut devices = vec![empty_device; device_count as usize];
        if device_count > 0 {
            let result = unsafe {
                ffi::arctracker_get_available_midi_devices(
                    self.handle,
                    devices.as_mut_ptr(),
                    device_count,
                )
            };
            if !result.success {
                return Err(c_string_to_rust(&result.error_message));
            }
        }
        Ok(devices.into_iter().map(MidiDeviceInfo::from).collect())
    }

    pub fn use_midi_device(&mut self, name: &str) -> Result<(), String> {
        let c_device_name = CString::new(name).map_err(|_| "Invalid device name")?;
        let result =
            unsafe { ffi::arctracker_use_midi_device(self.handle, c_device_name.as_ptr()) };
        if !result.success {
            return Err(c_string_to_rust(&result.error_message));
        }
        Ok(())
    }

    pub fn set_playback_channel(&mut self, channel: i32) -> Result<(), String> {
        let result = unsafe {
            ffi::arctracker_midi_set_playback_channel(self.handle, channel as c_int)
        };
        if !result.success {
            return Err(c_string_to_rust(&result.error_message));
        }
        Ok(())
    }

    pub fn set_playback_instrument(&mut self, instrument: u8) -> Result<(), String> {
        let result = unsafe {
            ffi::arctracker_midi_set_playback_instrument(self.handle, instrument)
        };
        if !result.success {
            return Err(c_string_to_rust(&result.error_message));
        }
        Ok(())
    }

    pub fn keyboard_note_on(&mut self, note: i32) -> Result<(), String>  {
        let result = unsafe {
            ffi::arctracker_midi_keyboard_note_on(self.handle, note)
        };
        if !result.success {
            return Err(c_string_to_rust(&result.error_message));
        }
        Ok(())
    }
}

impl Drop for ArctrackerMidi {
    fn drop(&mut self) {
        self.destroy();
    }
}
