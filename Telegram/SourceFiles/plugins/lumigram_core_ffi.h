#pragma once

// C ABI of the Rust plugin core (Telegram/SourceFiles/plugins/rust).
// The Rust crate owns manifest normalization, plugin archive parsing,
// permission storage, logging storage and safe-mode persistence.

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

const char *lumigram_core_version(void);
void lumigram_core_string_free(char *ptr);

// Manifest / archive
char *lumigram_manifest_parse_json(const char *json, const char *default_id);
char *lumigram_archive_parse_manifest(const char *archive_path);

// Permissions
void *lumigram_permissions_new(const char *data_dir);
void lumigram_permissions_free(void *store);
bool lumigram_permissions_is_granted(
	void *store,
	const char *plugin_id,
	const char *permission_id);
void lumigram_permissions_grant(
	void *store,
	const char *plugin_id,
	const char *permission_id);
void lumigram_permissions_revoke(
	void *store,
	const char *plugin_id,
	const char *permission_id);
void lumigram_permissions_revoke_all(void *store, const char *plugin_id);
char *lumigram_permissions_get_granted_json(void *store, const char *plugin_id);

// Logger
void *lumigram_logger_new(const char *data_dir);
void lumigram_logger_free(void *store);
void lumigram_logger_log(
	void *store,
	int32_t level,
	int32_t category,
	const char *plugin_id,
	const char *message,
	const char *stack_trace);
char *lumigram_logger_get_logs_json(
	void *store,
	int32_t min_level,
	int32_t category,
	const char *plugin_id,
	int32_t limit,
	int32_t offset);
void lumigram_logger_clear_all(void *store);

// Safe mode
void *lumigram_safe_mode_new(const char *data_dir);
void lumigram_safe_mode_free(void *store);
bool lumigram_safe_mode_is_safe_mode(void *store);
void lumigram_safe_mode_enter(void *store, const char *plugin_id);
void lumigram_safe_mode_exit(void *store);
char *lumigram_safe_mode_last_crashed(void *store);
void lumigram_safe_mode_record_crash(void *store, const char *plugin_id);
int32_t lumigram_safe_mode_get_crash_count(void *store, const char *plugin_id);
void lumigram_safe_mode_reset_crash_count(void *store, const char *plugin_id);
bool lumigram_safe_mode_has_crashed(void *store, const char *plugin_id);
void lumigram_safe_mode_clear_crash_history(void *store, const char *plugin_id);

#ifdef __cplusplus
} // extern "C"
#endif
