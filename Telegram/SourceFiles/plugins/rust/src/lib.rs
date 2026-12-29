//! C ABI for Lumigram Desktop's Rust plugin core.
//!
//! The C++ side keeps the Qt-facing classes (manifest struct, permission
//! manager, logger, safe mode) and delegates storage/parsing to this library.

mod archive;
mod logger;
mod manifest;
mod permissions;
mod safe_mode;

use std::ffi::{CStr, CString};
use std::os::raw::c_char;
use std::panic::{catch_unwind, AssertUnwindSafe};

fn cstr<'a>(ptr: *const c_char) -> Option<&'a str> {
    if ptr.is_null() {
        return None;
    }
    unsafe { CStr::from_ptr(ptr) }.to_str().ok()
}

fn into_c_string(value: String) -> *mut c_char {
    match CString::new(value) {
        Ok(s) => s.into_raw(),
        Err(_) => std::ptr::null_mut(),
    }
}

fn guard<T>(default: T, f: impl FnOnce() -> T) -> T {
    catch_unwind(AssertUnwindSafe(f)).unwrap_or(default)
}

#[no_mangle]
pub extern "C" fn lumigram_core_version() -> *const c_char {
    b"0.1.0\0".as_ptr() as *const c_char
}

#[no_mangle]
pub extern "C" fn lumigram_core_string_free(ptr: *mut c_char) {
    if !ptr.is_null() {
        unsafe {
            let _ = CString::from_raw(ptr);
        }
    }
}

// ---------------------------------------------------------------------------
// Manifest / archive parsing
// ---------------------------------------------------------------------------

#[no_mangle]
pub extern "C" fn lumigram_manifest_parse_json(
    json: *const c_char,
    default_id: *const c_char,
) -> *mut c_char {
    guard(std::ptr::null_mut(), || {
        let result = (|| -> Option<*mut c_char> {
            let json = cstr(json)?;
            let default_id = cstr(default_id).unwrap_or("plugin");
            let normalized = manifest::parse_manifest_to_json(json.as_bytes(), default_id)?;
            Some(into_c_string(normalized))
        })();
        result.unwrap_or(std::ptr::null_mut())
    })
}

#[no_mangle]
pub extern "C" fn lumigram_archive_parse_manifest(path: *const c_char) -> *mut c_char {
    guard(std::ptr::null_mut(), || {
        let result = (|| -> Option<*mut c_char> {
            let path = cstr(path)?;
            let normalized = archive::parse_archive_manifest(path)?;
            Some(into_c_string(normalized))
        })();
        result.unwrap_or(std::ptr::null_mut())
    })
}

// ---------------------------------------------------------------------------
// Permissions
// ---------------------------------------------------------------------------

pub struct PermissionStoreHandle(permissions::PermissionStore);

#[no_mangle]
pub extern "C" fn lumigram_permissions_new(data_dir: *const c_char) -> *mut PermissionStoreHandle {
    guard(std::ptr::null_mut(), || {
        let result = (|| -> Option<*mut PermissionStoreHandle> {
            let dir = cstr(data_dir)?;
            Some(Box::into_raw(Box::new(PermissionStoreHandle(
                permissions::PermissionStore::new(dir),
            ))))
        })();
        result.unwrap_or(std::ptr::null_mut())
    })
}

#[no_mangle]
pub extern "C" fn lumigram_permissions_free(store: *mut PermissionStoreHandle) {
    guard((), || {
        if !store.is_null() {
            unsafe {
                let _ = Box::from_raw(store);
            }
        }
    })
}

#[no_mangle]
pub extern "C" fn lumigram_permissions_is_granted(
    store: *const PermissionStoreHandle,
    plugin_id: *const c_char,
    permission_id: *const c_char,
) -> bool {
    guard(false, || {
        if store.is_null() {
            return false;
        }
        let (Some(plugin_id), Some(permission_id)) = (cstr(plugin_id), cstr(permission_id)) else {
            return false;
        };
        unsafe { &*store }.0.is_granted(plugin_id, permission_id)
    })
}

#[no_mangle]
pub extern "C" fn lumigram_permissions_grant(
    store: *const PermissionStoreHandle,
    plugin_id: *const c_char,
    permission_id: *const c_char,
) {
    guard((), || {
        if store.is_null() {
            return;
        }
        let (Some(plugin_id), Some(permission_id)) = (cstr(plugin_id), cstr(permission_id)) else {
            return;
        };
        unsafe { &*store }.0.grant(plugin_id, permission_id);
    })
}

#[no_mangle]
pub extern "C" fn lumigram_permissions_revoke(
    store: *const PermissionStoreHandle,
    plugin_id: *const c_char,
    permission_id: *const c_char,
) {
    guard((), || {
        if store.is_null() {
            return;
        }
        let (Some(plugin_id), Some(permission_id)) = (cstr(plugin_id), cstr(permission_id)) else {
            return;
        };
        unsafe { &*store }.0.revoke(plugin_id, permission_id);
    })
}

#[no_mangle]
pub extern "C" fn lumigram_permissions_revoke_all(
    store: *const PermissionStoreHandle,
    plugin_id: *const c_char,
) {
    guard((), || {
        if store.is_null() {
            return;
        }
        if let Some(plugin_id) = cstr(plugin_id) {
            unsafe { &*store }.0.revoke_all(plugin_id);
        }
    })
}

#[no_mangle]
pub extern "C" fn lumigram_permissions_get_granted_json(
    store: *const PermissionStoreHandle,
    plugin_id: *const c_char,
) -> *mut c_char {
    guard(std::ptr::null_mut(), || {
        if store.is_null() {
            return std::ptr::null_mut();
        }
        let Some(plugin_id) = cstr(plugin_id) else {
            return std::ptr::null_mut();
        };
        into_c_string(unsafe { &*store }.0.get_granted_json(plugin_id))
    })
}

// ---------------------------------------------------------------------------
// Logger
// ---------------------------------------------------------------------------

pub struct LoggerStoreHandle(logger::LoggerStore);

#[no_mangle]
pub extern "C" fn lumigram_logger_new(data_dir: *const c_char) -> *mut LoggerStoreHandle {
    guard(std::ptr::null_mut(), || {
        let result = (|| -> Option<*mut LoggerStoreHandle> {
            let dir = cstr(data_dir)?;
            Some(Box::into_raw(Box::new(LoggerStoreHandle(
                logger::LoggerStore::new(dir),
            ))))
        })();
        result.unwrap_or(std::ptr::null_mut())
    })
}

#[no_mangle]
pub extern "C" fn lumigram_logger_free(store: *mut LoggerStoreHandle) {
    guard((), || {
        if !store.is_null() {
            unsafe {
                let _ = Box::from_raw(store);
            }
        }
    })
}

#[no_mangle]
pub extern "C" fn lumigram_logger_log(
    store: *const LoggerStoreHandle,
    level: i32,
    category: i32,
    plugin_id: *const c_char,
    message: *const c_char,
    stack_trace: *const c_char,
) {
    guard((), || {
        if store.is_null() {
            return;
        }
        let plugin_id = cstr(plugin_id).unwrap_or("");
        let message = cstr(message).unwrap_or("");
        let stack_trace = cstr(stack_trace).unwrap_or("");
        unsafe { &*store }
            .0
            .log(level, category, plugin_id, message, stack_trace);
    })
}

#[no_mangle]
pub extern "C" fn lumigram_logger_get_logs_json(
    store: *const LoggerStoreHandle,
    min_level: i32,
    category: i32,
    plugin_id: *const c_char,
    limit: i32,
    offset: i32,
) -> *mut c_char {
    guard(std::ptr::null_mut(), || {
        if store.is_null() {
            return std::ptr::null_mut();
        }
        let plugin_id = cstr(plugin_id).unwrap_or("");
        let json = unsafe { &*store }
            .0
            .get_logs_json(min_level, category, plugin_id, limit, offset);
        into_c_string(json)
    })
}

#[no_mangle]
pub extern "C" fn lumigram_logger_clear_all(store: *const LoggerStoreHandle) {
    guard((), || {
        if store.is_null() {
            return;
        }
        unsafe { &*store }.0.clear_all();
    })
}

// ---------------------------------------------------------------------------
// Safe mode
// ---------------------------------------------------------------------------

pub struct SafeModeStoreHandle(safe_mode::SafeModeStore);

#[no_mangle]
pub extern "C" fn lumigram_safe_mode_new(data_dir: *const c_char) -> *mut SafeModeStoreHandle {
    guard(std::ptr::null_mut(), || {
        let result = (|| -> Option<*mut SafeModeStoreHandle> {
            let dir = cstr(data_dir)?;
            Some(Box::into_raw(Box::new(SafeModeStoreHandle(
                safe_mode::SafeModeStore::new(dir),
            ))))
        })();
        result.unwrap_or(std::ptr::null_mut())
    })
}

#[no_mangle]
pub extern "C" fn lumigram_safe_mode_free(store: *mut SafeModeStoreHandle) {
    guard((), || {
        if !store.is_null() {
            unsafe {
                let _ = Box::from_raw(store);
            }
        }
    })
}

#[no_mangle]
pub extern "C" fn lumigram_safe_mode_is_safe_mode(store: *const SafeModeStoreHandle) -> bool {
    guard(false, || {
        if store.is_null() {
            return false;
        }
        unsafe { &*store }.0.is_safe_mode()
    })
}

#[no_mangle]
pub extern "C" fn lumigram_safe_mode_enter(
    store: *const SafeModeStoreHandle,
    plugin_id: *const c_char,
) {
    guard((), || {
        if store.is_null() {
            return;
        }
        let plugin_id = cstr(plugin_id).unwrap_or("");
        unsafe { &*store }.0.enter_safe_mode(plugin_id);
    })
}

#[no_mangle]
pub extern "C" fn lumigram_safe_mode_exit(store: *const SafeModeStoreHandle) {
    guard((), || {
        if store.is_null() {
            return;
        }
        unsafe { &*store }.0.exit_safe_mode();
    })
}

#[no_mangle]
pub extern "C" fn lumigram_safe_mode_last_crashed(
    store: *const SafeModeStoreHandle,
) -> *mut c_char {
    guard(std::ptr::null_mut(), || {
        if store.is_null() {
            return std::ptr::null_mut();
        }
        into_c_string(unsafe { &*store }.0.last_crashed_plugin())
    })
}

#[no_mangle]
pub extern "C" fn lumigram_safe_mode_record_crash(
    store: *const SafeModeStoreHandle,
    plugin_id: *const c_char,
) {
    guard((), || {
        if store.is_null() {
            return;
        }
        let plugin_id = cstr(plugin_id).unwrap_or("");
        unsafe { &*store }.0.record_crash(plugin_id);
    })
}

#[no_mangle]
pub extern "C" fn lumigram_safe_mode_get_crash_count(
    store: *const SafeModeStoreHandle,
    plugin_id: *const c_char,
) -> i32 {
    guard(0, || {
        if store.is_null() {
            return 0;
        }
        let plugin_id = cstr(plugin_id).unwrap_or("");
        unsafe { &*store }.0.get_crash_count(plugin_id)
    })
}

#[no_mangle]
pub extern "C" fn lumigram_safe_mode_reset_crash_count(
    store: *const SafeModeStoreHandle,
    plugin_id: *const c_char,
) {
    guard((), || {
        if store.is_null() {
            return;
        }
        let plugin_id = cstr(plugin_id).unwrap_or("");
        unsafe { &*store }.0.reset_crash_count(plugin_id);
    })
}

#[no_mangle]
pub extern "C" fn lumigram_safe_mode_has_crashed(
    store: *const SafeModeStoreHandle,
    plugin_id: *const c_char,
) -> bool {
    guard(false, || {
        if store.is_null() {
            return false;
        }
        let plugin_id = cstr(plugin_id).unwrap_or("");
        unsafe { &*store }.0.has_crashed(plugin_id)
    })
}

#[no_mangle]
pub extern "C" fn lumigram_safe_mode_clear_crash_history(
    store: *const SafeModeStoreHandle,
    plugin_id: *const c_char,
) {
    guard((), || {
        if store.is_null() {
            return;
        }
        let plugin_id = cstr(plugin_id).unwrap_or("");
        unsafe { &*store }.0.clear_crash_history(plugin_id);
    })
}

// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------

#[cfg(test)]
mod tests {
    use super::*;

    fn tmp_dir(tag: &str) -> String {
        let dir =
            std::env::temp_dir().join(format!("lumigram_core_test_{}_{}", tag, std::process::id()));
        let _ = std::fs::remove_dir_all(&dir);
        std::fs::create_dir_all(&dir).unwrap();
        dir.to_string_lossy().into_owned()
    }

    fn free_string(ptr: *mut c_char) -> String {
        assert!(!ptr.is_null());
        let s = unsafe { CStr::from_ptr(ptr) }.to_str().unwrap().to_owned();
        lumigram_core_string_free(ptr);
        s
    }

    #[test]
    fn manifest_defaults_and_arrays() {
        let json = CString::new(
            r#"{"name":"Demo","version":"1.2.3","permissions":["a"," b "],"python":{"requirements":["x","x","y"]},"min_sdk":"30"}"#,
        )
        .unwrap();
        let default_id = CString::new("demo.default").unwrap();
        let out = lumigram_manifest_parse_json(json.as_ptr(), default_id.as_ptr());
        let parsed: serde_json::Value = serde_json::from_str(&free_string(out)).unwrap();
        assert_eq!(parsed["id"], "demo.default");
        assert_eq!(parsed["name"], "Demo");
        assert_eq!(parsed["version"], "1.2.3");
        assert_eq!(parsed["type"], "cpp");
        assert_eq!(parsed["min_sdk"], 30);
        assert_eq!(parsed["entrypoint"], "plugin:Plugin");
        assert_eq!(parsed["permissions"], serde_json::json!(["a", "b"]));
        assert_eq!(parsed["python_requirements"], serde_json::json!(["x", "y"]));
    }

    #[test]
    fn manifest_rejects_invalid() {
        let bad = CString::new("not json").unwrap();
        let id = CString::new("x").unwrap();
        let out = lumigram_manifest_parse_json(bad.as_ptr(), id.as_ptr());
        assert!(out.is_null());
    }

    #[test]
    fn permissions_roundtrip() {
        let dir = tmp_dir("perms");
        let cdir = CString::new(dir.clone()).unwrap();
        let store = lumigram_permissions_new(cdir.as_ptr());
        assert!(!store.is_null());
        let plugin = CString::new("demo").unwrap();
        let perm = CString::new("lumigram.spy_mode").unwrap();
        assert!(!lumigram_permissions_is_granted(
            store,
            plugin.as_ptr(),
            perm.as_ptr()
        ));
        lumigram_permissions_grant(store, plugin.as_ptr(), perm.as_ptr());
        assert!(lumigram_permissions_is_granted(
            store,
            plugin.as_ptr(),
            perm.as_ptr()
        ));
        let json = free_string(lumigram_permissions_get_granted_json(
            store,
            plugin.as_ptr(),
        ));
        assert_eq!(json, r#"["lumigram.spy_mode"]"#);
        lumigram_permissions_free(store);

        let store2 = lumigram_permissions_new(cdir.as_ptr());
        assert!(lumigram_permissions_is_granted(
            store2,
            plugin.as_ptr(),
            perm.as_ptr()
        ));
        lumigram_permissions_revoke_all(store2, plugin.as_ptr());
        assert!(!lumigram_permissions_is_granted(
            store2,
            plugin.as_ptr(),
            perm.as_ptr()
        ));
        lumigram_permissions_free(store2);
        let _ = std::fs::remove_dir_all(&dir);
    }

    #[test]
    fn logger_roundtrip_and_filters() {
        let dir = tmp_dir("logs");
        let cdir = CString::new(dir.clone()).unwrap();
        let store = lumigram_logger_new(cdir.as_ptr());
        let core = CString::new("core").unwrap();
        let demo = CString::new("demo").unwrap();
        let msg = CString::new("hello").unwrap();
        let empty = CString::new("").unwrap();
        lumigram_logger_log(store, 1, 6, core.as_ptr(), msg.as_ptr(), empty.as_ptr());
        lumigram_logger_log(store, 3, 6, demo.as_ptr(), msg.as_ptr(), empty.as_ptr());
        let all = free_string(lumigram_logger_get_logs_json(
            store,
            -1,
            -1,
            empty.as_ptr(),
            50,
            0,
        ));
        let parsed: Vec<serde_json::Value> = serde_json::from_str(&all).unwrap();
        assert_eq!(parsed.len(), 2);
        assert_eq!(parsed[0]["pid"], "demo");
        let filtered = free_string(lumigram_logger_get_logs_json(
            store,
            3,
            -1,
            demo.as_ptr(),
            50,
            0,
        ));
        let parsed: Vec<serde_json::Value> = serde_json::from_str(&filtered).unwrap();
        assert_eq!(parsed.len(), 1);
        assert_eq!(parsed[0]["level"], 3);
        lumigram_logger_clear_all(store);
        lumigram_logger_free(store);

        let store2 = lumigram_logger_new(cdir.as_ptr());
        let after = free_string(lumigram_logger_get_logs_json(
            store2,
            -1,
            -1,
            empty.as_ptr(),
            50,
            0,
        ));
        assert_eq!(after, "[]");
        lumigram_logger_free(store2);
        let _ = std::fs::remove_dir_all(&dir);
    }

    #[test]
    fn safe_mode_roundtrip() {
        let dir = tmp_dir("safe");
        let cdir = CString::new(dir.clone()).unwrap();
        let store = lumigram_safe_mode_new(cdir.as_ptr());
        let plugin = CString::new("demo").unwrap();
        assert!(!lumigram_safe_mode_is_safe_mode(store));
        lumigram_safe_mode_record_crash(store, plugin.as_ptr());
        assert!(lumigram_safe_mode_is_safe_mode(store));
        assert!(lumigram_safe_mode_has_crashed(store, plugin.as_ptr()));
        assert_eq!(
            lumigram_safe_mode_get_crash_count(store, plugin.as_ptr()),
            1
        );
        let last = free_string(lumigram_safe_mode_last_crashed(store));
        assert_eq!(last, "demo");
        lumigram_safe_mode_exit(store);
        assert!(!lumigram_safe_mode_is_safe_mode(store));
        lumigram_safe_mode_clear_crash_history(store, plugin.as_ptr());
        assert!(!lumigram_safe_mode_has_crashed(store, plugin.as_ptr()));
        lumigram_safe_mode_free(store);
        let _ = std::fs::remove_dir_all(&dir);
    }

    #[test]
    fn archive_manifest_from_zip() {
        let dir = tmp_dir("archive");
        let archive_path = std::path::Path::new(&dir).join("demo.plugin");
        {
            let file = std::fs::File::create(&archive_path).unwrap();
            let mut zip = zip::ZipWriter::new(file);
            let options = zip::write::FileOptions::default();
            zip.start_file("readme.txt", options).unwrap();
            std::io::Write::write_all(&mut zip, b"hello").unwrap();
            zip.start_file("metadata.json", options).unwrap();
            std::io::Write::write_all(&mut zip, br#"{"name":"Zip Demo","version":"2.0.0"}"#)
                .unwrap();
            zip.finish().unwrap();
        }
        let cpath = CString::new(archive_path.to_string_lossy().into_owned()).unwrap();
        let out = lumigram_archive_parse_manifest(cpath.as_ptr());
        let parsed: serde_json::Value = serde_json::from_str(&free_string(out)).unwrap();
        assert_eq!(parsed["id"], "demo");
        assert_eq!(parsed["name"], "Zip Demo");
        assert_eq!(parsed["version"], "2.0.0");
        let _ = std::fs::remove_dir_all(&dir);
    }
}
