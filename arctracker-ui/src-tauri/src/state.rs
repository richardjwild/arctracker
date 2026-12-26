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

use std::path::PathBuf;
use std::sync::{Arc, Mutex};

use crate::arctracker::{Arctracker, ArctrackerMidi};

pub struct AppState {
    pub tracker: Arc<Mutex<Arctracker>>,
    pub midi: Mutex<Option<ArctrackerMidi>>,
}

#[derive(Default)]
pub struct PendingOpenRequest(Mutex<Option<PathBuf>>);

impl PendingOpenRequest {
    pub fn set(&self, path: PathBuf) {
        *self.0.lock().unwrap() = Some(path);
    }
    pub fn take(&self) -> Option<PathBuf> {
        self.0.lock().unwrap().take()
    }
}
