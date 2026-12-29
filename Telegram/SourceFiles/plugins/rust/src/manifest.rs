use serde::Serialize;
use serde_json::Value;

#[derive(Debug, Clone, Serialize)]
pub struct NormalizedManifest {
    pub id: String,
    pub name: String,
    pub version: String,
    pub author: String,
    pub description: String,
    pub min_sdk: i64,
    pub min_lumigram_version: String,
    #[serde(rename = "type")]
    pub plugin_type: String,
    pub entrypoint: String,
    pub cpp_library: String,
    pub requirements: String,
    pub priority: i64,
    pub signer: String,
    pub signature_algo: String,
    pub permissions: Vec<String>,
    pub optional_permissions: Vec<String>,
    pub modules: Vec<String>,
    pub python_requirements: Vec<String>,
}

fn str_field(obj: &serde_json::Map<String, Value>, key: &str) -> Option<String> {
    obj.get(key).and_then(Value::as_str).map(str::to_owned)
}

fn int_field(obj: &serde_json::Map<String, Value>, key: &str, default: i64) -> i64 {
    match obj.get(key) {
        Some(Value::Number(n)) => n.as_i64().unwrap_or(default),
        Some(Value::String(s)) => s.trim().parse::<i64>().unwrap_or(default),
        _ => default,
    }
}

fn str_array(obj: &serde_json::Map<String, Value>, key: &str) -> Vec<String> {
    let mut out = Vec::new();
    if let Some(arr) = obj.get(key).and_then(Value::as_array) {
        for v in arr {
            if let Some(s) = v.as_str() {
                let s = s.trim();
                if !s.is_empty() {
                    out.push(s.to_owned());
                }
            }
        }
    }
    out
}

pub fn parse_manifest(json: &[u8], default_id: &str) -> Option<NormalizedManifest> {
    let doc: Value = serde_json::from_slice(json).ok()?;
    let root = doc.as_object()?;

    let id = str_field(root, "id")
        .filter(|s| !s.trim().is_empty())
        .unwrap_or_else(|| default_id.to_owned());
    let name = str_field(root, "name")
        .filter(|s| !s.trim().is_empty())
        .unwrap_or_else(|| id.clone());
    let version = str_field(root, "version")
        .filter(|s| !s.trim().is_empty())
        .unwrap_or_else(|| "0.0.0".to_owned());
    let author = str_field(root, "author").unwrap_or_default();
    let description = str_field(root, "description").unwrap_or_default();
    let min_sdk = int_field(root, "min_sdk", 26);
    let min_lumigram_version = str_field(root, "min_lumigram_version")
        .filter(|s| !s.trim().is_empty())
        .unwrap_or_else(|| "1.0.0".to_owned());

    let plugin_type = if str_field(root, "type").as_deref() == Some("python") {
        "python"
    } else {
        "cpp"
    }
    .to_owned();

    let entrypoint = str_field(root, "entrypoint")
        .filter(|s| !s.is_empty())
        .or_else(|| str_field(root, "entry_point").filter(|s| !s.is_empty()))
        .unwrap_or_else(|| "plugin:Plugin".to_owned());

    let cpp_library = str_field(root, "cpp_library").unwrap_or_default();
    let requirements = str_field(root, "requirements").unwrap_or_default();
    let priority = int_field(root, "priority", 0);
    let signer = str_field(root, "signer").unwrap_or_default();
    let signature_algo = str_field(root, "signature_algo").unwrap_or_default();

    let permissions = str_array(root, "permissions");
    let optional_permissions = str_array(root, "optional_permissions");
    let modules = str_array(root, "modules");

    let mut python_requirements = Vec::new();
    if let Some(python) = root.get("python").and_then(Value::as_object) {
        if let Some(arr) = python.get("requirements").and_then(Value::as_array) {
            for v in arr {
                if let Some(s) = v.as_str() {
                    let dep = s.trim();
                    if !dep.is_empty() && !python_requirements.iter().any(|d| d == dep) {
                        python_requirements.push(dep.to_owned());
                    }
                }
            }
        }
    }

    Some(NormalizedManifest {
        id,
        name,
        version,
        author,
        description,
        min_sdk,
        min_lumigram_version,
        plugin_type,
        entrypoint,
        cpp_library,
        requirements,
        priority,
        signer,
        signature_algo,
        permissions,
        optional_permissions,
        modules,
        python_requirements,
    })
}

pub fn parse_manifest_to_json(json: &[u8], default_id: &str) -> Option<String> {
    let manifest = parse_manifest(json, default_id)?;
    serde_json::to_string(&manifest).ok()
}
