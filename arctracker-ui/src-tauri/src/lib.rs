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

pub mod arctracker;
mod ffi;
pub mod state;

use crate::arctracker::{
    default_module_params, AudioDeviceInfo, InterpolationType, MidiDeviceInfo, NewModuleParams,
    PlaybackState, UiPlayerSnapshot, VolumeMappingType,
};
use crate::arctracker::{
    InstrumentUpdate, Module, PatternEvent, PatternLine, PlayerEvent, Sample, UiExportState,
    UiPeakLevels,
};
pub use crate::state::AppState;
use crate::state::PendingOpenRequest;
use std::sync::Arc;
use tauri::{AppHandle, State};

#[tauri::command]
fn get_available_outputs(state: State<Arc<AppState>>) -> Result<Vec<AudioDeviceInfo>, String> {
    let mut tracker = state.tracker.lock().unwrap();
    tracker.get_available_outputs()
}

#[tauri::command]
fn use_output(
    state: State<Arc<AppState>>,
    device_index: i32,
    name: String,
    host_api_name: String,
    sample_rate: Option<u32>,
) -> Result<(), String> {
    let mut tracker = state.tracker.lock().unwrap();
    tracker
        .use_output(device_index, &name, &host_api_name, sample_rate)
        .map_err(|e| e)?;
    Ok(())
}

#[tauri::command]
fn use_default_output(state: State<Arc<AppState>>, sample_rate: Option<u32>) -> Result<(), String> {
    let mut tracker = state.tracker.lock().unwrap();
    tracker.use_default_output(sample_rate).map_err(|e| e)?;
    Ok(())
}

#[tauri::command]
fn get_playback_state(state: State<Arc<AppState>>) -> Result<PlaybackState, String> {
    let mut tracker = state.tracker.lock().unwrap();
    tracker.get_playback_state()
}

#[tauri::command]
fn get_available_midi_devices(state: State<Arc<AppState>>) -> Result<Vec<MidiDeviceInfo>, String> {
    let mut midi = state.midi.lock().unwrap();
    if let Some(midi) = midi.as_mut() {
        let midi_devices = midi.get_available_midi_devices().map_err(|e| e)?;
        return Ok(midi_devices);
    }
    Ok(vec![])
}

#[tauri::command]
fn use_midi_device(state: State<Arc<AppState>>, device_name: String) -> Result<(), String> {
    let mut midi = state.midi.lock().unwrap();
    if let Some(midi) = midi.as_mut() {
        midi.use_midi_device(&device_name).map_err(|e| e)?;
    }
    Ok(())
}

#[tauri::command]
fn set_midi_playback_channel(state: State<Arc<AppState>>, channel: i32) -> Result<(), String> {
    let mut midi = state.midi.lock().unwrap();
    if let Some(midi) = midi.as_mut() {
        midi.set_playback_channel(channel).map_err(|e| e)?;
    }
    Ok(())
}

#[tauri::command]
fn set_midi_playback_instrument(state: State<Arc<AppState>>, instrument: u8) -> Result<(), String> {
    let mut midi = state.midi.lock().unwrap();
    if let Some(midi) = midi.as_mut() {
        midi.set_playback_instrument(instrument).map_err(|e| e)?;
    }
    Ok(())
}

#[tauri::command]
fn current_module(state: State<Arc<AppState>>) -> Result<Module, String> {
    let mut tracker = state.tracker.lock().unwrap();
    tracker.current_module()
}

#[tauri::command]
fn load_module(path: String, state: State<Arc<AppState>>) -> Result<Module, String> {
    let mut tracker = state.tracker.lock().unwrap();
    let info = tracker.load_module_with_info(&path).map_err(|e| e)?;
    tracker.start().map_err(|e| e.message)?;
    Ok(info)
}

#[tauri::command]
fn create_module(state: State<Arc<AppState>>) -> Result<Module, String> {
    let mut tracker = state.tracker.lock().unwrap();
    let info = tracker
        .create_module(default_module_params())
        .map_err(|e| e.message)?;
    tracker.start().map_err(|e| e.message)?;
    Ok(info)
}

#[tauri::command]
fn create_module_using_defaults(
    params: NewModuleParams,
    state: State<Arc<AppState>>,
) -> Result<Module, String> {
    let mut tracker = state.tracker.lock().unwrap();
    let info = tracker.create_module(params).map_err(|e| e.message)?;
    tracker.start().map_err(|e| e.message)?;
    Ok(info)
}

#[tauri::command]
fn save_module(path: String, format: arctracker::FormatType, state: State<Arc<AppState>>) -> Result<(), String> {
    let mut tracker = state.tracker.lock().unwrap();
    tracker.save_module(&path, format)?;
    Ok(())
}

#[tauri::command]
fn restart_player(state: State<Arc<AppState>>) -> Result<(), String> {
    let mut tracker = state.tracker.lock().unwrap();
    tracker.shutdown().map_err(|e| e.message)?;
    tracker.start().map_err(|e| e.message)?;
    Ok(())
}

#[tauri::command]
fn poll_playback_events(state: State<Arc<AppState>>) -> Result<Vec<PlayerEvent>, String> {
    let mut tracker = state
        .tracker
        .lock()
        .map_err(|_| "Failed to lock Arctracker state".to_string())?;
    tracker.poll_playback_events()
}

#[tauri::command]
fn poll_export_events(state: State<Arc<AppState>>) -> Result<Vec<PlayerEvent>, String> {
    let mut tracker = state
        .tracker
        .lock()
        .map_err(|_| "Failed to lock Arctracker state".to_string())?;
    tracker.poll_export_events()
}

#[tauri::command]
fn toggle_play(state: State<Arc<AppState>>) -> Result<(), String> {
    let mut tracker = state.tracker.lock().unwrap();
    tracker.toggle_play().map_err(|e| e)?;
    Ok(())
}

#[tauri::command]
fn toggle_loop(state: State<Arc<AppState>>) -> Result<(), String> {
    let mut tracker = state.tracker.lock().unwrap();
    tracker.toggle_loop().map_err(|e| e)?;
    Ok(())
}

#[tauri::command]
fn seek(
    state: State<Arc<AppState>>,
    new_sequence_pos: i32,
    new_pattern_pos: i32,
) -> Result<(), String> {
    let mut tracker = state.tracker.lock().unwrap();
    tracker.seek(new_sequence_pos, new_pattern_pos).map_err(|e| e)?;
    Ok(())
}

#[tauri::command]
fn toggle_track_mute(state: State<Arc<AppState>>, track: i32) -> Result<(), String> {
    let mut tracker = state.tracker.lock().unwrap();
    tracker.toggle_track_mute(track).map_err(|e| e)?;
    Ok(())
}

#[tauri::command]
fn silence_all_audio(state: State<Arc<AppState>>) -> Result<(), String> {
    let mut tracker = state.tracker.lock().unwrap();
    tracker.silence_all_audio().map_err(|e| e)?;
    Ok(())
}

#[tauri::command]
fn set_effects_displayed(
    state: State<Arc<AppState>>,
    track: i32,
    effects_displayed: i32,
) -> Result<(), String> {
    let mut tracker = state.tracker.lock().unwrap();
    tracker.set_effects_displayed(track, effects_displayed)
}

#[tauri::command]
fn get_player_snapshot(
    state: State<Arc<AppState>>,
    displayed_pattern_no: Option<u32>,
    num_tracks: i32,
) -> Result<UiPlayerSnapshot, String> {
    let mut tracker = state.tracker.lock().unwrap();
    tracker.get_player_snapshot(displayed_pattern_no, num_tracks)
}

#[tauri::command]
fn get_and_reset_peak_levels(state: State<Arc<AppState>>) -> Result<UiPeakLevels, String> {
    let mut tracker = state.tracker.lock().unwrap();
    tracker.get_and_reset_peak_levels()
}

#[tauri::command]
fn get_pattern(
    pattern_no: i32,
    num_lines: i32,
    num_tracks: i32,
    state: State<Arc<AppState>>,
) -> Result<Vec<PatternLine>, String> {
    let mut tracker = state.tracker.lock().unwrap();
    tracker.get_pattern(pattern_no, num_lines, num_tracks)
}

#[tauri::command]
fn default_save_path(module_path: String) -> String {
    std::path::Path::new(&module_path)
        .with_extension("arctm")
        .to_string_lossy()
        .to_string()
}

#[tauri::command]
fn default_export_path(module_path: String) -> String {
    std::path::Path::new(&module_path)
        .with_extension("wav")
        .to_string_lossy()
        .to_string()
}

#[tauri::command]
fn export_audio(export_path: String, sample_rate: i32, state: State<Arc<AppState>>) -> Result<(), String> {
    let mut tracker = state.tracker.lock().unwrap();
    tracker.export_audio(&export_path, sample_rate).map_err(|e| e.message)?;
    Ok(())
}

#[tauri::command]
fn export_sample(
    instrument_no: i32,
    export_path: String,
    state: State<Arc<AppState>>,
) -> Result<(), String> {
    let mut tracker = state.tracker.lock().unwrap();
    tracker
        .export_sample(instrument_no, &export_path)
        .map_err(|e| e.message)?;
    Ok(())
}

#[tauri::command]
fn get_export_state(state: State<Arc<AppState>>) -> Result<UiExportState, String> {
    let mut tracker = state.tracker.lock().unwrap();
    tracker.get_export_state()
}

#[tauri::command]
fn export_cleanup(state: State<Arc<AppState>>) -> Result<(), String> {
    let mut tracker = state.tracker.lock().unwrap();
    tracker.export_cleanup().map_err(|e| e.message)?;
    Ok(())
}

#[tauri::command]
fn keyboard_note_on(state: State<Arc<AppState>>, note: i32) -> Result<(), String> {
    let mut midi = state.midi.lock().unwrap();
    if let Some(midi) = midi.as_mut() {
        midi.keyboard_note_on(note).map_err(|e| e)?;
    }
    Ok(())
}

#[tauri::command]
fn set_master_gain(state: State<Arc<AppState>>, master_gain: f32) -> Result<(), String> {
    let mut tracker = state.tracker.lock().unwrap();
    tracker.set_master_gain(master_gain).map_err(|e| e)?;
    Ok(())
}

#[tauri::command]
fn edit_get_event(
    state: State<Arc<AppState>>,
    pattern_no: i32,
    pattern_index: i32,
    track: i32,
) -> Result<PatternEvent, String> {
    let mut tracker = state.tracker.lock().unwrap();
    let result = tracker
        .edit_get_event(pattern_no, pattern_index, track)
        .map_err(|e| e.message)?;
    Ok(result)
}

#[tauri::command]
fn edit_set_event(
    state: State<Arc<AppState>>,
    pattern_no: i32,
    pattern_index: i32,
    track: i32,
    new_event: PatternEvent,
) -> Result<(), String> {
    let mut tracker = state.tracker.lock().unwrap();
    tracker
        .edit_set_event(pattern_no, pattern_index, track, new_event)
        .map_err(|e| e.message)?;
    Ok(())
}

#[tauri::command]
fn edit_get_sequence(
    state: State<Arc<AppState>>,
    expected_sequence_len: i32,
) -> Result<Vec<i32>, String> {
    let mut tracker = state.tracker.lock().unwrap();
    let result = tracker
        .edit_get_sequence(expected_sequence_len)
        .map_err(|e| e.message)?;
    Ok(result)
}

#[tauri::command]
fn edit_set_sequence(state: State<Arc<AppState>>, new_sequence: Vec<i32>) -> Result<(), String> {
    let mut tracker = state.tracker.lock().unwrap();
    tracker
        .edit_set_sequence(&new_sequence)
        .map_err(|e| e.message)?;
    Ok(())
}

#[tauri::command]
fn edit_create_pattern(state: State<Arc<AppState>>, pattern_length: i32) -> Result<i32, String> {
    let mut tracker = state.tracker.lock().unwrap();
    let pattern_no = tracker
        .edit_create_pattern(pattern_length)
        .map_err(|e| e.message)?;
    Ok(pattern_no)
}

#[tauri::command]
fn edit_delete_pattern(state: State<Arc<AppState>>, pattern_no: i32) -> Result<(), String> {
    let mut tracker = state.tracker.lock().unwrap();
    tracker
        .edit_delete_pattern(pattern_no)
        .map_err(|e| e.message)?;
    Ok(())
}

#[tauri::command]
fn edit_set_pattern_length(
    state: State<Arc<AppState>>,
    pattern_no: i32,
    new_length: i32,
) -> Result<(), String> {
    let mut tracker = state.tracker.lock().unwrap();
    tracker
        .edit_set_pattern_length(pattern_no, new_length)
        .map_err(|e| e.message)?;
    Ok(())
}

#[tauri::command]
fn edit_update_instrument(
    state: State<Arc<AppState>>,
    instrument_index: u8,
    instrument_update: InstrumentUpdate,
) -> Result<(), String> {
    let mut tracker = state.tracker.lock().unwrap();
    tracker
        .edit_update_instrument(instrument_index, instrument_update)
        .map_err(|e| e.message)?;
    Ok(())
}

#[tauri::command]
fn edit_load_sample(state: State<Arc<AppState>>, path: String) -> Result<Sample, String> {
    let mut tracker = state.tracker.lock().unwrap();
    let sample = tracker.edit_load_sample(&path).map_err(|e| e.message)?;
    Ok(sample)
}

#[tauri::command]
fn edit_set_module_meta_data(
    state: State<Arc<AppState>>,
    name: String,
    author: String,
    default_pattern_length: u16,
    interpolation_type: InterpolationType,
    volume_mapping_type: VolumeMappingType,
    relative_pitch_bend: bool,
) -> Result<(), String> {
    let mut tracker = state.tracker.lock().unwrap();
    tracker
        .edit_set_module_meta_data(
            name,
            author,
            default_pattern_length,
            interpolation_type,
            volume_mapping_type,
            relative_pitch_bend,
        )
        .map_err(|e| e.message)?;
    Ok(())
}

#[tauri::command]
fn edit_set_num_tracks(
    state: State<Arc<AppState>>,
    num_tracks: i32,
    init_new_tracks: bool,
) -> Result<(), String> {
    let mut tracker = state.tracker.lock().unwrap();
    tracker
        .edit_set_num_tracks(num_tracks, init_new_tracks)
        .map_err(|e| e.message)?;
    Ok(())
}

#[tauri::command]
fn edit_set_tempo(
    state: State<Arc<AppState>>,
    lines_per_beat: u8,
    beats_per_minute: u8,
) -> Result<(), String> {
    let mut tracker = state.tracker.lock().unwrap();
    tracker
        .edit_set_tempo(lines_per_beat, beats_per_minute)
        .map_err(|e| e.message)?;
    Ok(())
}

#[tauri::command]
fn edit_set_panning(state: State<Arc<AppState>>, track: u8, panning: u8) -> Result<(), String> {
    let mut tracker = state.tracker.lock().unwrap();
    tracker
        .edit_set_panning(track, panning)
        .map_err(|e| e.message)?;
    Ok(())
}

#[tauri::command]
fn take_pending_open_request(state: State<'_, PendingOpenRequest>) -> Option<String> {
    state.take().map(|path| path.to_string_lossy().into_owned())
}

#[tauri::command]
fn exit_successfully(app: AppHandle) {
    app.exit(0);
}

#[tauri::command]
fn exit_unsuccessfully(app: AppHandle) {
    app.exit(1);
}

pub fn build_app(app_state: Arc<AppState>) -> tauri::Builder<tauri::Wry> {
    tauri::Builder::default()
        .plugin(tauri_plugin_os::init())
        .plugin(
            tauri_plugin_log::Builder::new()
                .level(tauri_plugin_log::log::LevelFilter::Debug)
                .max_file_size(50_000 /* bytes */)
                .build(),
        )
        .plugin(tauri_plugin_fs::init())
        .plugin(tauri_plugin_store::Builder::new().build())
        .plugin(tauri_plugin_dialog::init())
        .manage(app_state)
        .manage(PendingOpenRequest::default())
        .invoke_handler(tauri::generate_handler![
            get_available_outputs,
            use_output,
            use_default_output,
            get_playback_state,
            get_available_midi_devices,
            use_midi_device,
            set_midi_playback_channel,
            set_midi_playback_instrument,
            current_module,
            load_module,
            save_module,
            create_module,
            create_module_using_defaults,
            restart_player,
            poll_playback_events,
            poll_export_events,
            toggle_play,
            toggle_loop,
            seek,
            toggle_track_mute,
            silence_all_audio,
            set_effects_displayed,
            get_player_snapshot,
            get_and_reset_peak_levels,
            get_pattern,
            default_save_path,
            default_export_path,
            export_audio,
            export_sample,
            get_export_state,
            export_cleanup,
            keyboard_note_on,
            set_master_gain,
            edit_get_event,
            edit_set_event,
            edit_get_sequence,
            edit_set_sequence,
            edit_create_pattern,
            edit_delete_pattern,
            edit_set_pattern_length,
            edit_update_instrument,
            edit_load_sample,
            edit_set_module_meta_data,
            edit_set_num_tracks,
            edit_set_tempo,
            edit_set_panning,
            take_pending_open_request,
            exit_successfully,
            exit_unsuccessfully,
        ])
}
