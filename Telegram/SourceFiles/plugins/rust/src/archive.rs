use std::fs::File;
use std::io::Read;
use std::path::Path;

use crate::manifest::parse_manifest_to_json;

const MAX_MANIFEST_SIZE: u64 = 1024 * 1024;

fn manifest_priority(name: &str) -> Option<u8> {
    let normalized = name.trim_start_matches("./").trim_start_matches('/');
    match normalized {
        "metadata.json" => Some(0),
        "lumigram-plugin.json" => Some(1),
        "plugin.json" => Some(2),
        _ => None,
    }
}

fn manifest_basename_priority(name: &str) -> Option<u8> {
    let base = name.rsplit('/').next().unwrap_or(name);
    match base {
        "metadata.json" => Some(3),
        "lumigram-plugin.json" => Some(4),
        "plugin.json" => Some(5),
        _ => None,
    }
}

pub fn parse_archive_manifest(archive_path: &str) -> Option<String> {
    let path = Path::new(archive_path);
    let file = File::open(path).ok()?;
    let mut archive = zip::ZipArchive::new(file).ok()?;

    let mut best: Option<(u8, String, usize)> = None;
    for index in 0..archive.len() {
        let entry = match archive.by_index(index) {
            Ok(entry) => entry,
            Err(_) => continue,
        };
        if entry.is_dir() {
            continue;
        }
        let name = entry.name().to_owned();
        let priority = manifest_priority(&name).or_else(|| manifest_basename_priority(&name));
        if let Some(priority) = priority {
            let better = match &best {
                Some((p, _, _)) => priority < *p,
                None => true,
            };
            if better {
                best = Some((priority, name, index));
            }
        }
    }

    let (_, _, index) = best?;
    let mut entry = archive.by_index(index).ok()?;
    let mut data = Vec::new();
    entry
        .by_ref()
        .take(MAX_MANIFEST_SIZE)
        .read_to_end(&mut data)
        .ok()?;

    let default_id = path
        .file_stem()
        .and_then(|s| s.to_str())
        .unwrap_or("plugin");
    parse_manifest_to_json(&data, default_id)
}
