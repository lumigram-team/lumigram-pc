# Lumigram Desktop plugin core (Rust)

Partial Rust rewrite of Lumigram Desktop's plugin infrastructure. The Qt-facing
classes stay in C++ (`plugin_manifest`, `permission_manager`, `plugin_logger`,
`plugin_safe_mode`), while parsing and persistence live here:

- `manifest.rs` — normalizes `metadata.json` / `plugin.json` into a stable
  manifest shape (defaults, type detection, string arrays, Python deps).
- `archive.rs` — reads `metadata.json` (or legacy names) straight out of a
  `.plugin` / `.lplug` / `.zip` archive, with a 1 MiB manifest cap.
- `permissions.rs` — per-plugin permission grants persisted to
  `plugin_permissions.json`.
- `logger.rs` — bounded (10 000 entries) plugin log persisted to
  `plugin_logs.json`.
- `safe_mode.rs` — crash counters and safe-mode state in
  `plugin_safe_mode.json`.

The crate is compiled as a `staticlib` and linked into `lumigram::plugins`
through `Telegram/cmake/lumigram_plugins.cmake`. The C ABI is declared in
`../lumigram_core_ffi.h`; every entry point catches Rust panics and never
unwinds into C++.

## Build & test

```bash
cargo test
cargo build --release
```

`cargo` is required when configuring the desktop build; CMake fails early with
a readable message if the toolchain is missing. The crate is built for the host
by default, so native builds work as-is; cross-compiling the desktop client
requires setting `CARGO_BUILD_TARGET` (or a per-target `--target`) to match the
C++ toolchain.
