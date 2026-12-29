use std::collections::{BTreeMap, BTreeSet};
use std::fs;
use std::path::{Path, PathBuf};
use std::sync::Mutex;

pub struct PermissionStore {
    inner: Mutex<Permissions>,
}

struct Permissions {
    data_dir: PathBuf,
    grants: BTreeMap<String, BTreeSet<String>>,
}

impl PermissionStore {
    pub fn new(data_dir: &str) -> Self {
        let dir = PathBuf::from(data_dir);
        let _ = fs::create_dir_all(&dir);
        let grants = load(&dir);
        PermissionStore {
            inner: Mutex::new(Permissions {
                data_dir: dir,
                grants,
            }),
        }
    }

    pub fn is_granted(&self, plugin_id: &str, permission_id: &str) -> bool {
        let guard = self.inner.lock().unwrap_or_else(|e| e.into_inner());
        guard
            .grants
            .get(plugin_id)
            .map(|set| set.contains(permission_id))
            .unwrap_or(false)
    }

    pub fn grant(&self, plugin_id: &str, permission_id: &str) {
        let mut guard = self.inner.lock().unwrap_or_else(|e| e.into_inner());
        guard
            .grants
            .entry(plugin_id.to_owned())
            .or_default()
            .insert(permission_id.to_owned());
        save(&guard);
    }

    pub fn revoke(&self, plugin_id: &str, permission_id: &str) {
        let mut guard = self.inner.lock().unwrap_or_else(|e| e.into_inner());
        let mut changed = false;
        if let Some(set) = guard.grants.get_mut(plugin_id) {
            changed = set.remove(permission_id);
        }
        if changed {
            save(&guard);
        }
    }

    pub fn revoke_all(&self, plugin_id: &str) {
        let mut guard = self.inner.lock().unwrap_or_else(|e| e.into_inner());
        if guard.grants.remove(plugin_id).is_some() {
            save(&guard);
        }
    }

    pub fn get_granted_json(&self, plugin_id: &str) -> String {
        let guard = self.inner.lock().unwrap_or_else(|e| e.into_inner());
        let items: Vec<&String> = guard
            .grants
            .get(plugin_id)
            .map(|set| set.iter().collect())
            .unwrap_or_default();
        serde_json::to_string(&items).unwrap_or_else(|_| "[]".to_owned())
    }
}

fn grants_path(data_dir: &Path) -> PathBuf {
    data_dir.join("plugin_permissions.json")
}

fn load(data_dir: &Path) -> BTreeMap<String, BTreeSet<String>> {
    let mut result = BTreeMap::new();
    let bytes = match fs::read(grants_path(data_dir)) {
        Ok(bytes) => bytes,
        Err(_) => return result,
    };
    let root: serde_json::Value = match serde_json::from_slice(&bytes) {
        Ok(value) => value,
        Err(_) => return result,
    };
    let obj = match root.as_object() {
        Some(obj) => obj,
        None => return result,
    };
    for (plugin_id, value) in obj {
        if let Some(arr) = value.as_array() {
            let set: BTreeSet<String> = arr
                .iter()
                .filter_map(|v| v.as_str().map(str::to_owned))
                .collect();
            result.insert(plugin_id.clone(), set);
        }
    }
    result
}

fn save(state: &Permissions) {
    let root = serde_json::Value::Object(
        state
            .grants
            .iter()
            .map(|(plugin_id, perms)| {
                (
                    plugin_id.clone(),
                    serde_json::Value::Array(
                        perms
                            .iter()
                            .map(|p| serde_json::Value::String(p.clone()))
                            .collect(),
                    ),
                )
            })
            .collect(),
    );
    if let Ok(bytes) = serde_json::to_vec_pretty(&root) {
        let _ = fs::create_dir_all(&state.data_dir);
        let _ = fs::write(grants_path(&state.data_dir), bytes);
    }
}
