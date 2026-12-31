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

use std::os::raw::{c_char, c_int};

pub const AUDIO_DEVICE_NAME_LEN: usize = 256;
pub const HOST_API_NAME_LEN: usize = 256;
pub const MIDI_DEVICE_NAME_LEN: usize = 128;

#[repr(C)]
pub struct ArctrackerHandle {
    _private: [u8; 0],
}

#[repr(C)]
pub struct MidiHandle {
    _private: [u8; 0],
}

#[repr(C)]
#[derive(Copy, Clone)]
pub struct ArctrackerInitResult {
    pub arctracker_handle: *mut ArctrackerHandle,
    pub midi_handle: *mut MidiHandle,
}

#[repr(C)]
#[derive(Copy, Clone)]
pub struct AudioDeviceInfo {
    pub device_index: c_int,
    pub name: [c_char; AUDIO_DEVICE_NAME_LEN],
    pub host_api_name: [c_char; HOST_API_NAME_LEN],
}

#[repr(C)]
#[derive(Copy, Clone)]
pub struct MidiDeviceInfo {
    pub name: [c_char; MIDI_DEVICE_NAME_LEN],
}

#[repr(C)]
#[derive(Copy, Clone)]
pub struct UiPlaybackState {
    pub running: bool,
    pub sample_rate: f64,
    pub reported_latency: f64,
}

#[repr(C)]
#[derive(Copy, Clone)]
pub struct NewModuleParams {
    pub num_tracks: c_int,
    pub default_pattern_length: c_int,
    pub lines_per_beat: c_int,
    pub beats_per_minute: c_int,
    pub author: *const c_char,
}

#[derive(Copy, Clone)]
#[repr(i32)]
pub enum FormatType {
    ARCTM = 0,
    MUSX = 1,
    DSKT = 2,
    MOD = 3,
}

impl From<crate::arctracker::FormatType> for FormatType {
    fn from(format_type: crate::arctracker::FormatType) -> Self {
        match format_type {
            crate::arctracker::FormatType::ARCTM => FormatType::ARCTM,
            crate::arctracker::FormatType::MUSX => FormatType::MUSX,
            crate::arctracker::FormatType::DSKT => FormatType::DSKT,
            crate::arctracker::FormatType::MOD => FormatType::MOD,
        }
    }
}

#[derive(Copy, Clone)]
#[repr(i32)]
pub enum PlayerEventType {
    PlayerError = 0,
    UserMidiNoteOn = 1,
}

#[repr(C)]
#[derive(Copy, Clone)]
pub struct PlayerErrorEventData {
    pub error_message: [c_char; 256],
}

#[repr(C)]
#[derive(Copy, Clone)]
pub struct PlayerMidiNoteEventData {
    pub midi_note: c_int,
}

#[repr(C)]
#[derive(Copy, Clone)]
pub union PlayerEventData {
    pub player_error: PlayerErrorEventData,
    pub midi_note: PlayerMidiNoteEventData,
}

#[repr(C)]
pub struct PlayerEvent {
    pub event_type: PlayerEventType,
    pub data: PlayerEventData,
}

#[allow(dead_code)]
#[derive(Copy, Clone)]
#[repr(i32)]
pub enum PlayerCommandType {
    TogglePlay = 0,
    Seek = 1,
    MidiNoteOn = 2,
    MidiNoteOff = 3,
    KeyboardNoteOn = 4,
    KeyboardNoteOff = 5,
    ToggleLoop = 6,
    SetMasterGain = 7,
    TrackMuteStateChanged = 8,
    InstrumentUpdated = 9,
    PlaybackPolicyUpdated = 10,
    InitialBpmChanged = 11,
    InitialPanningChanged = 12,
    SilenceAllAudio = 13,
}

#[repr(C)]
#[derive(Copy, Clone)]
pub struct SeekCommand {
    pub new_sequence_pos: c_int,
    pub new_pattern_pos: c_int,
}

#[repr(C)]
#[derive(Copy, Clone)]
pub struct MidiNoteOnCommand {
    pub track: c_int,
    pub instrument_no: u8,
    pub note: c_int,
    pub velocity: u8,
}

#[repr(C)]
#[derive(Copy, Clone)]
pub struct KeyboardNoteOnCommand {
    pub track: c_int,
    pub instrument_no: u8,
    pub note: c_int,
}

#[repr(C)]
#[derive(Copy, Clone)]
pub struct NoteOffCommand {
    pub track: c_int,
    pub instrument_no: u8,
}

#[repr(C)]
#[derive(Copy, Clone)]
pub struct MasterGainCommand {
    pub master_gain: f32,
}

#[repr(C)]
#[derive(Copy, Clone)]
pub struct TrackMuteCommand {
    pub track: c_int,
}

#[repr(C)]
#[derive(Copy, Clone)]
pub struct NoDataCommand {
    pub unused: u8,
}

#[repr(C)]
#[derive(Copy, Clone)]
pub union PlayerCommandData {
    pub no_data_command: NoDataCommand,
    pub seek: SeekCommand,
    pub midi_note_on: MidiNoteOnCommand,
    pub keyboard_note_on: KeyboardNoteOnCommand,
    pub note_off: NoteOffCommand,
    pub master_gain: MasterGainCommand,
    pub track_mute: TrackMuteCommand,
}

#[repr(C)]
pub struct PlayerCommand {
    pub cmd_type: PlayerCommandType,
    pub data: PlayerCommandData,
}

#[repr(C)]
pub struct UiSampleInfo {
    pub sample_index: c_int,
    pub sample_length: c_int,
    pub sample_rate: f32,
    pub base_note: c_int,
    pub fine_tuning: c_int,
}

#[repr(C)]
#[derive(Copy, Clone)]
pub struct UiSampleSlice {
    pub offset: c_int,
    pub length: c_int,
}

#[repr(C)]
pub struct UiInstrumentInfo {
    pub assigned: bool,
    pub name: [c_char; 33],
    pub default_volume: c_int,
    pub transpose: c_int,
    pub repeats: bool,
    pub repeat_start: c_int,
    pub repeat_end: c_int,
    pub sample_info: UiSampleInfo,
    pub sample_slices: [UiSampleSlice; 256],
}

#[repr(C)]
pub struct UiInstrumentUpdate {
    pub assigned: bool,
    pub name: [c_char; 33],
    pub default_volume: c_int,
    pub base_note: c_int,
    pub fine_tuning: c_int,
    pub transpose: c_int,
    pub sample_index: c_int,
    pub repeats: bool,
    pub repeat_start: c_int,
    pub repeat_end: c_int,
}

#[repr(C)]
pub enum UiInterpolationType {
    ARCTRACKER = 0,
    ARCHIMEDES = 1,
}

#[repr(C)]
pub enum UiVolumeMappingType {
    ARCHIMEDES = 0,
    AMIGA = 1,
}

#[repr(C)]
pub struct UiModuleInfo {
    pub name: [c_char; 65],
    pub author: [c_char; 65],
    pub num_tracks: c_int,
    pub tune_length: c_int,
    pub num_patterns: c_int,
    pub master_gain: f32,
    pub default_pattern_length: c_int,
    pub lines_per_beat: c_int,
    pub initial_bpm: c_int,
    pub interpolation_type: UiInterpolationType,
    pub volume_mapping_type: UiVolumeMappingType,
    pub relative_pitch_bend: bool,
}

#[repr(C)]
#[derive(Clone, Copy, Debug)]
pub struct UiEffect {
    pub effect_code: [c_int; 2],
    pub effect_data: [c_int; 2],
}

#[repr(C)]
#[derive(Clone, Copy)]
pub struct UiPatternEvent {
    pub note: c_int,
    pub sample_no: c_int,
    pub effects: [UiEffect; 4],
}

#[repr(C)]
pub struct UiTransportState {
    pub playing: bool,
    pub playback_available: bool,
    pub looping: bool,
    pub sequence_pos: c_int,
    pub pattern_index: c_int,
    pub pattern_no: c_int,
    pub pattern_length: c_int,
    pub current_bpm: c_int,
}

#[repr(C)]
pub struct UiTrackState {
    pub muted: bool,
    pub panning: c_int,
    pub effects_displayed: c_int,
}

#[repr(C)]
pub struct UiPeakLevels {
    pub left: f32,
    pub right: f32,
}

#[repr(C)]
pub struct UiExportState {
    pub running: bool,
    pub percent_complete: c_int,
    pub failed: bool,
    pub error_message: [c_char; 256],
}

#[repr(C)]
pub struct ApiResult {
    pub success: bool,
    pub error_message: [c_char; 256],
}

#[link(name = "arctracker")]
extern "C" {
    pub fn arctracker_init(handles: *mut ArctrackerInitResult) -> ApiResult;
    pub fn arctracker_get_available_output_count(
        handle: *mut ArctrackerHandle,
        available_output_count: *mut c_int
    ) -> ApiResult;
    pub fn arctracker_get_available_outputs(
        handle: *mut ArctrackerHandle,
        output_devices: *mut AudioDeviceInfo,
        requested_outputs: c_int,
    ) -> ApiResult;
    pub fn arctracker_use_output(
        handle: *mut ArctrackerHandle,
        device_index: c_int,
        name: *const c_char,
        host_api_name: *const c_char,
        sample_rate: u32,
    ) -> ApiResult;
    pub fn arctracker_use_default_output(
        handle: *mut ArctrackerHandle,
        sample_rate: u32,
    ) -> ApiResult;
    pub fn arctracker_get_playback_state(
        handle: *mut ArctrackerHandle,
        playback_state: *mut UiPlaybackState,
    ) -> ApiResult;
    pub fn arctracker_get_available_midi_count(
        handle: *mut MidiHandle,
        available_midi_count: *mut c_int,
    ) -> ApiResult;
    pub fn arctracker_get_available_midi_devices(
        handle: *mut MidiHandle,
        devices: *mut MidiDeviceInfo,
        requested_count: c_int,
    ) -> ApiResult;
    pub fn arctracker_use_midi_device(handle: *mut MidiHandle, name: *const c_char) -> ApiResult;
    pub fn arctracker_midi_set_playback_channel(handle: *mut MidiHandle, channel: c_int) -> ApiResult;
    pub fn arctracker_midi_set_playback_instrument(handle: *mut MidiHandle, instrument: u8) -> ApiResult;
    pub fn arctracker_midi_keyboard_note_on(handle: *mut MidiHandle, note: c_int) -> ApiResult;
    pub fn arctracker_get_current_module(
        handle: *mut ArctrackerHandle,
        module_info: *mut UiModuleInfo,
    ) -> ApiResult;
    pub fn arctracker_module_load(
        handle: *mut ArctrackerHandle,
        mod_filename: *const c_char,
        module_info: *mut UiModuleInfo,
    ) -> ApiResult;
    pub fn arctracker_module_save(
        handle: *mut ArctrackerHandle,
        mod_filename: *const c_char,
        format: FormatType,
    ) -> ApiResult;
    pub fn arctracker_module_create(
        handle: *mut ArctrackerHandle,
        params: NewModuleParams,
        module_info: *mut UiModuleInfo,
    ) -> ApiResult;
    pub fn arctracker_get_instrument_info(
        handle: *mut ArctrackerHandle,
        slot: u8,
        instrument_info: *mut UiInstrumentInfo,
    ) -> ApiResult;
    pub fn arctracker_get_pattern_lengths(
        handle: *mut ArctrackerHandle,
        pattern_lengths: *mut c_int,
        num_patterns: c_int,
    ) -> ApiResult;
    pub fn arctracker_player_start(handle: *mut ArctrackerHandle) -> ApiResult;
    pub fn arctracker_player_cmd(
        handle: *mut ArctrackerHandle,
        command: *const PlayerCommand,
    ) -> ApiResult;
    pub fn arctracker_poll_playback_event(
        handle: *mut ArctrackerHandle,
        event_found: *mut bool,
        event: *mut PlayerEvent,
    ) -> ApiResult;
    pub fn arctracker_poll_export_event(
        handle: *mut ArctrackerHandle,
        event_found: *mut bool,
        event: *mut PlayerEvent,
    ) -> ApiResult;
    pub fn arctracker_get_transport_state(
        handle: *mut ArctrackerHandle,
        out_state: *mut UiTransportState,
    ) -> ApiResult;
    pub fn arctracker_get_track_state(
        handle: *mut ArctrackerHandle,
        num_tracks: c_int,
        track_state: *mut UiTrackState,
    ) -> ApiResult;
    pub fn arctracker_toggle_mute_state(handle: *mut ArctrackerHandle, track: c_int) -> ApiResult;
    pub fn arctracker_set_effects_displayed(
        handle: *mut ArctrackerHandle,
        track: c_int,
        effects_displayed: c_int,
    ) -> ApiResult;
    pub fn arctracker_get_and_reset_peak_levels(
        handle: *mut ArctrackerHandle,
        peak_levels: *mut UiPeakLevels,
    ) -> ApiResult;
    pub fn arctracker_get_pattern(
        handle: *mut ArctrackerHandle,
        pattern_no: c_int,
        pattern_buffer: *mut UiPatternEvent,
        requested_lines: c_int,
        requested_tracks: c_int,
    ) -> ApiResult;
    pub fn arctracker_export_audio(
        handle: *mut ArctrackerHandle,
        output_filename: *const c_char,
        sample_rate: c_int,
    ) -> ApiResult;
    pub fn arctracker_export_sample(
        handle: *mut ArctrackerHandle,
        instrument_no: c_int,
        output_filename: *const c_char,
    ) -> ApiResult;
    pub fn arctracker_get_export_state(
        handle: *mut ArctrackerHandle,
        export_state: *mut UiExportState,
    ) -> ApiResult;
    pub fn arctracker_export_cleanup(handle: *mut ArctrackerHandle) -> ApiResult;
    pub fn arctracker_edit_get_event(
        handle: *mut ArctrackerHandle,
        pattern_no: c_int,
        pattern_index: c_int,
        track: c_int,
        event: *mut UiPatternEvent,
    ) -> ApiResult;
    pub fn arctracker_edit_set_event(
        handle: *mut ArctrackerHandle,
        pattern_no: c_int,
        pattern_index: c_int,
        track: c_int,
        event: *mut UiPatternEvent,
    ) -> ApiResult;
    pub fn arctracker_edit_get_sequence(
        handle: *mut ArctrackerHandle,
        sequence: *mut c_int,
        expected_sequence_len: c_int,
    ) -> ApiResult;
    pub fn arctracker_edit_set_sequence(
        handle: *mut ArctrackerHandle,
        new_sequence: *const c_int,
        new_sequence_len: c_int,
    ) -> ApiResult;
    pub fn arctracker_edit_create_pattern(
        handle: *mut ArctrackerHandle,
        pattern_length: c_int,
        new_pattern_no: *mut c_int,
    ) -> ApiResult;
    pub fn arctracker_edit_delete_pattern(
        handle: *mut ArctrackerHandle,
        pattern_no: c_int,
    ) -> ApiResult;
    pub fn arctracker_edit_set_pattern_length(
        handle: *mut ArctrackerHandle,
        pattern_no: c_int,
        new_length: c_int,
    ) -> ApiResult;
    pub fn arctracker_edit_set_instrument(
        handle: *mut ArctrackerHandle,
        slot: u8,
        new_instrument: UiInstrumentUpdate,
    ) -> ApiResult;
    pub fn arctracker_edit_load_sample(
        handle: *mut ArctrackerHandle,
        filename: *const c_char,
        sample_info: *mut UiSampleInfo,
    ) -> ApiResult;
    pub fn arctracker_edit_set_module_meta_data(
        handle: *mut ArctrackerHandle,
        name: *const c_char,
        author: *const c_char,
        default_pattern_length: c_int,
        interpolation_type: UiInterpolationType,
        volume_mapping_type: UiVolumeMappingType,
        relative_pitch_bend: bool,
    ) -> ApiResult;
    pub fn arctracker_edit_set_num_tracks(
        handle: *mut ArctrackerHandle,
        num_tracks: c_int,
        init_new_tracks: bool,
    ) -> ApiResult;
    pub fn arctracker_edit_set_tempo(
        handle: *mut ArctrackerHandle,
        lines_per_beat: u8,
        beats_per_minute: u8,
    ) -> ApiResult;
    pub fn arctracker_edit_set_panning(
        handle: *mut ArctrackerHandle,
        track: u8,
        panning: u8,
    ) -> ApiResult;
    pub fn arctracker_player_shutdown(handle: *mut ArctrackerHandle) -> ApiResult;
    pub fn arctracker_destroy(handle: *mut ArctrackerHandle) -> ApiResult;
    pub fn arctracker_midi_destroy(handle: *mut MidiHandle) -> ApiResult;
}
