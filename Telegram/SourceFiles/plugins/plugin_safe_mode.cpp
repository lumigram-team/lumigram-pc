#include "plugins/plugin_safe_mode.h"
#include "plugins/lumigram_core_ffi.h"

#include <QtCore/QDebug>

namespace Plugins {

auto PluginSafeMode::Instance() -> PluginSafeMode & {
	static PluginSafeMode instance;
	return instance;
}

PluginSafeMode::~PluginSafeMode() {
	if (_rust) {
		lumigram_safe_mode_free(_rust);
		_rust = nullptr;
	}
}

void PluginSafeMode::initialize(const QString &dataDir) {
	if (_rust) {
		lumigram_safe_mode_free(_rust);
		_rust = nullptr;
	}
	auto dir = dataDir.toUtf8();
	_rust = lumigram_safe_mode_new(dir.constData());
}

bool PluginSafeMode::isSafeMode() const {
	return _rust && lumigram_safe_mode_is_safe_mode(_rust);
}

void PluginSafeMode::enterSafeMode(const QString &crashedPluginId) {
	if (!_rust) {
		return;
	}
	auto plugin = crashedPluginId.toUtf8();
	lumigram_safe_mode_enter(_rust, plugin.constData());
}

void PluginSafeMode::exitSafeMode() {
	if (_rust) {
		lumigram_safe_mode_exit(_rust);
	}
}

auto PluginSafeMode::getLastCrashedPlugin() const -> QString {
	if (!_rust) {
		return QString();
	}
	auto ptr = lumigram_safe_mode_last_crashed(_rust);
	if (!ptr) {
		return QString();
	}
	auto result = QString::fromUtf8(ptr);
	lumigram_core_string_free(ptr);
	return result;
}

void PluginSafeMode::recordCrash(const QString &pluginId) {
	if (!_rust) {
		return;
	}
	auto plugin = pluginId.toUtf8();
	lumigram_safe_mode_record_crash(_rust, plugin.constData());
}

auto PluginSafeMode::getCrashCount(const QString &pluginId) const -> int {
	if (!_rust) {
		return 0;
	}
	auto plugin = pluginId.toUtf8();
	return lumigram_safe_mode_get_crash_count(_rust, plugin.constData());
}

void PluginSafeMode::resetCrashCount(const QString &pluginId) {
	if (!_rust) {
		return;
	}
	auto plugin = pluginId.toUtf8();
	lumigram_safe_mode_reset_crash_count(_rust, plugin.constData());
}

bool PluginSafeMode::hasCrashed(const QString &pluginId) const {
	if (!_rust) {
		return false;
	}
	auto plugin = pluginId.toUtf8();
	return lumigram_safe_mode_has_crashed(_rust, plugin.constData());
}

void PluginSafeMode::clearCrashHistory(const QString &pluginId) {
	if (!_rust) {
		return;
	}
	auto plugin = pluginId.toUtf8();
	lumigram_safe_mode_clear_crash_history(_rust, plugin.constData());
}

} // namespace Plugins
