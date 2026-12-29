use serde::{Deserialize, Serialize};
use std::fs;
use std::path::{Path, PathBuf};
use std::sync::Mutex;
use std::time::{SystemTime, UNIX_EPOCH};

const MAX_ENTRIES: usize = 10000;

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct LogEntry {
    pub id: i64,
    pub ts: i64,
    pub level: i32,
    pub cat: i32,
    #[serde(default)]
    pub pid: String,
    #[serde(default)]
    pub msg: String,
    #[serde(default, skip_serializing_if = "String::is_empty")]
    pub st: String,
}

pub struct LoggerStore {
    inner: Mutex<LoggerState>,
}

struct LoggerState {
    data_dir: PathBuf,
    next_id: i64,
    entries: Vec<LogEntry>,
}

impl LoggerStore {
    pub fn new(data_dir: &str) -> Self {
        let dir = PathBuf::from(data_dir);
        let _ = fs::create_dir_all(&dir);
        let (entries, next_id) = load(&dir);
        LoggerStore {
            inner: Mutex::new(LoggerState {
                data_dir: dir,
                next_id,
                entries,
            }),
        }
    }

    pub fn log(
        &self,
        level: i32,
        category: i32,
        plugin_id: &str,
        message: &str,
        stack_trace: &str,
    ) {
        let mut guard = self.inner.lock().unwrap_or_else(|e| e.into_inner());
        let now = SystemTime::now()
            .duration_since(UNIX_EPOCH)
            .map(|d| d.as_secs() as i64)
            .unwrap_or(0);
        let entry = LogEntry {
            id: guard.next_id,
            ts: now,
            level,
            cat: category,
            pid: plugin_id.to_owned(),
            msg: message.to_owned(),
            st: stack_trace.to_owned(),
        };
        guard.next_id += 1;
        guard.entries.push(entry);
        trim_excess(&mut guard);
        save(&guard);
    }

    pub fn get_logs_json(
        &self,
        min_level: i32,
        category: i32,
        plugin_id: &str,
        limit: i32,
        offset: i32,
    ) -> String {
        let guard = self.inner.lock().unwrap_or_else(|e| e.into_inner());
        let mut result: Vec<&LogEntry> = Vec::new();
        let mut skip = offset.max(0) as usize;
        let max = limit.max(0) as usize;
        for entry in guard.entries.iter().rev() {
            if min_level >= 0 && entry.level < min_level {
                continue;
            }
            if category >= 0 && entry.cat != category {
                continue;
            }
            if !plugin_id.is_empty() && entry.pid != plugin_id {
                continue;
            }
            if skip > 0 {
                skip -= 1;
                continue;
            }
            result.push(entry);
            if max > 0 && result.len() >= max {
                break;
            }
        }
        let owned: Vec<LogEntry> = result.into_iter().cloned().collect();
        serde_json::to_string(&owned).unwrap_or_else(|_| "[]".to_owned())
    }

    pub fn clear_all(&self) {
        let mut guard = self.inner.lock().unwrap_or_else(|e| e.into_inner());
        guard.entries.clear();
        guard.next_id = 1;
        save(&guard);
    }
}

fn log_path(data_dir: &Path) -> PathBuf {
    data_dir.join("plugin_logs.json")
}

fn load(data_dir: &Path) -> (Vec<LogEntry>, i64) {
    let bytes = match fs::read(log_path(data_dir)) {
        Ok(bytes) => bytes,
        Err(_) => return (Vec::new(), 1),
    };
    let entries: Vec<LogEntry> = match serde_json::from_slice(&bytes) {
        Ok(entries) => entries,
        Err(_) => return (Vec::new(), 1),
    };
    let next_id = entries.last().map(|e| e.id.saturating_add(1)).unwrap_or(1);
    (entries, next_id)
}

fn trim_excess(state: &mut LoggerState) {
    if state.entries.len() > MAX_ENTRIES {
        let excess = state.entries.len() - MAX_ENTRIES;
        state.entries.drain(0..excess);
    }
}

fn save(state: &LoggerState) {
    if let Ok(bytes) = serde_json::to_vec(&state.entries) {
        let _ = fs::create_dir_all(&state.data_dir);
        let _ = fs::write(log_path(&state.data_dir), bytes);
    }
}
