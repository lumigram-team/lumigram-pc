use serde::{Deserialize, Serialize};
use std::collections::{BTreeMap, BTreeSet};
use std::fs;
use std::path::{Path, PathBuf};
use std::sync::Mutex;

const MAX_CRASHES_BEFORE_SAFE: i32 = 1;

#[derive(Default, Serialize, Deserialize)]
struct SafeModeData {
    #[serde(default)]
    safe_mode: bool,
    #[serde(default)]
    last_crash: String,
    #[serde(default)]
    crashed: BTreeSet<String>,
    #[serde(default)]
    counts: BTreeMap<String, i32>,
}

pub struct SafeModeStore {
    inner: Mutex<SafeModeState>,
}

struct SafeModeState {
    data_dir: PathBuf,
    data: SafeModeData,
}

impl SafeModeStore {
    pub fn new(data_dir: &str) -> Self {
        let dir = PathBuf::from(data_dir);
        let _ = fs::create_dir_all(&dir);
        let data = load(&dir);
        SafeModeStore {
            inner: Mutex::new(SafeModeState {
                data_dir: dir,
                data,
            }),
        }
    }

    pub fn is_safe_mode(&self) -> bool {
        let guard = self.inner.lock().unwrap_or_else(|e| e.into_inner());
        guard.data.safe_mode
    }

    pub fn enter_safe_mode(&self, plugin_id: &str) {
        let mut guard = self.inner.lock().unwrap_or_else(|e| e.into_inner());
        guard.data.safe_mode = true;
        guard.data.last_crash = plugin_id.to_owned();
        save(&guard);
    }

    pub fn exit_safe_mode(&self) {
        let mut guard = self.inner.lock().unwrap_or_else(|e| e.into_inner());
        guard.data.safe_mode = false;
        guard.data.last_crash.clear();
        save(&guard);
    }

    pub fn last_crashed_plugin(&self) -> String {
        let guard = self.inner.lock().unwrap_or_else(|e| e.into_inner());
        guard.data.last_crash.clone()
    }

    pub fn record_crash(&self, plugin_id: &str) {
        let mut guard = self.inner.lock().unwrap_or_else(|e| e.into_inner());
        let count = {
            let count = guard.data.counts.entry(plugin_id.to_owned()).or_insert(0);
            *count = count.saturating_add(1);
            *count
        };
        guard.data.crashed.insert(plugin_id.to_owned());
        if count >= MAX_CRASHES_BEFORE_SAFE {
            guard.data.safe_mode = true;
            guard.data.last_crash = plugin_id.to_owned();
        }
        save(&guard);
    }

    pub fn get_crash_count(&self, plugin_id: &str) -> i32 {
        let guard = self.inner.lock().unwrap_or_else(|e| e.into_inner());
        guard.data.counts.get(plugin_id).copied().unwrap_or(0)
    }

    pub fn reset_crash_count(&self, plugin_id: &str) {
        let mut guard = self.inner.lock().unwrap_or_else(|e| e.into_inner());
        if guard.data.counts.remove(plugin_id).is_some() {
            save(&guard);
        }
    }

    pub fn has_crashed(&self, plugin_id: &str) -> bool {
        let guard = self.inner.lock().unwrap_or_else(|e| e.into_inner());
        guard.data.crashed.contains(plugin_id)
    }

    pub fn clear_crash_history(&self, plugin_id: &str) {
        let mut guard = self.inner.lock().unwrap_or_else(|e| e.into_inner());
        let a = guard.data.crashed.remove(plugin_id);
        let b = guard.data.counts.remove(plugin_id).is_some();
        if a || b {
            save(&guard);
        }
    }
}

fn safe_mode_path(data_dir: &Path) -> PathBuf {
    data_dir.join("plugin_safe_mode.json")
}

fn load(data_dir: &Path) -> SafeModeData {
    let bytes = match fs::read(safe_mode_path(data_dir)) {
        Ok(bytes) => bytes,
        Err(_) => return SafeModeData::default(),
    };
    serde_json::from_slice(&bytes).unwrap_or_default()
}

fn save(state: &SafeModeState) {
    if let Ok(bytes) = serde_json::to_vec_pretty(&state.data) {
        let _ = fs::create_dir_all(&state.data_dir);
        let _ = fs::write(safe_mode_path(&state.data_dir), bytes);
    }
}
