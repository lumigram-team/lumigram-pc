#pragma once

#include <QtCore/QString>

namespace Plugins {

class PluginSafeMode {
public:
	static auto Instance() -> PluginSafeMode &;

	void initialize(const QString &dataDir);

	bool isSafeMode() const;
	void enterSafeMode(const QString &crashedPluginId);
	void exitSafeMode();
	auto getLastCrashedPlugin() const -> QString;

	void recordCrash(const QString &pluginId);
	auto getCrashCount(const QString &pluginId) const -> int;
	void resetCrashCount(const QString &pluginId);
	bool hasCrashed(const QString &pluginId) const;
	void clearCrashHistory(const QString &pluginId);

private:
	PluginSafeMode() = default;
	~PluginSafeMode();

	// Opaque handle to the Rust SafeModeStore.
	void *_rust = nullptr;
};

} // namespace Plugins
