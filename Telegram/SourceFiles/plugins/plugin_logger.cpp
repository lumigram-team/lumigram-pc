#include "plugins/plugin_logger.h"
#include "base/basic_types.h"
#include "plugins/lumigram_core_ffi.h"

#include <QtCore/QJsonDocument>
#include <QtCore/QJsonObject>
#include <QtCore/QJsonArray>
#include <QtCore/QDebug>

namespace Plugins {

auto PluginLogger::Instance() -> PluginLogger & {
	static PluginLogger instance;
	return instance;
}

PluginLogger::~PluginLogger() {
	if (_rust) {
		lumigram_logger_free(_rust);
		_rust = nullptr;
	}
}

void PluginLogger::initialize(const QString &dataDir) {
	if (_rust) {
		return;
	}
	auto dir = dataDir.toUtf8();
	_rust = lumigram_logger_new(dir.constData());
}

void PluginLogger::log(Level level, Category category,
	const QString &pluginId, const QString &message,
	const QString &stackTrace) {
	if (!_rust) {
		return;
	}
	auto plugin = pluginId.toUtf8();
	auto text = message.toUtf8();
	auto stack = stackTrace.toUtf8();
	lumigram_logger_log(
		_rust,
		static_cast<int32_t>(level),
		static_cast<int32_t>(category),
		plugin.constData(),
		text.constData(),
		stack.constData());
}

void PluginLogger::d(const QString &pluginId, const QString &message) {
	log(Level::Debug, Category::General, pluginId, message);
}

void PluginLogger::i(const QString &pluginId, const QString &message) {
	log(Level::Info, Category::General, pluginId, message);
}

void PluginLogger::w(const QString &pluginId, const QString &message) {
	log(Level::Warning, Category::General, pluginId, message);
}

void PluginLogger::e(const QString &pluginId, const QString &message, const QString &stackTrace) {
	log(Level::Error, Category::General, pluginId, message, stackTrace);
}

auto PluginLogger::getLogs(
	std::optional<Level> minLevel,
	std::optional<Category> category,
	const QString &pluginId,
	int limit,
	int offset) const -> std::vector<Entry> {
	auto result = std::vector<Entry>();
	if (!_rust) {
		return result;
	}
	auto plugin = pluginId.toUtf8();
	auto ptr = lumigram_logger_get_logs_json(
		_rust,
		minLevel.has_value() ? static_cast<int32_t>(minLevel.value()) : -1,
		category.has_value() ? static_cast<int32_t>(category.value()) : -1,
		plugin.constData(),
		limit,
		offset);
	if (!ptr) {
		return result;
	}
	auto json = QByteArray(ptr);
	lumigram_core_string_free(ptr);

	auto doc = QJsonDocument::fromJson(json);
	for (const auto &value : doc.array()) {
		auto obj = value.toObject();
		auto entry = Entry();
		entry.id = obj.value(u"id"_q).toVariant().toLongLong();
		entry.timestamp = obj.value(u"ts"_q).toVariant().toLongLong();
		entry.level = static_cast<Level>(obj.value(u"level"_q).toInt(1));
		entry.category = static_cast<Category>(obj.value(u"cat"_q).toInt(6));
		entry.pluginId = obj.value(u"pid"_q).toString();
		entry.message = obj.value(u"msg"_q).toString();
		entry.stackTrace = obj.value(u"st"_q).toString();
		result.push_back(std::move(entry));
	}
	return result;
}

void PluginLogger::clearAll() {
	if (_rust) {
		lumigram_logger_clear_all(_rust);
	}
}

auto PluginLogger::LevelToString(Level level) -> const char * {
	switch (level) {
	case Level::Debug: return "DEBUG";
	case Level::Info: return "INFO";
	case Level::Warning: return "WARNING";
	case Level::Error: return "ERROR";
	case Level::Fatal: return "FATAL";
	}
	return "UNKNOWN";
}

auto PluginLogger::CategoryToString(Category category) -> const char * {
	switch (category) {
	case Category::PluginLoader: return "PLUGIN_LOADER";
	case Category::PluginExecution: return "PLUGIN_EXECUTION";
	case Category::Permissions: return "PERMISSIONS";
	case Category::UI: return "UI";
	case Category::Network: return "NETWORK";
	case Category::Security: return "SECURITY";
	case Category::General: return "GENERAL";
	}
	return "UNKNOWN";
}

auto PluginLogger::FormatEntry(const Entry &entry) -> QString {
	auto ts = QDateTime::fromSecsSinceEpoch(entry.timestamp).toString(u"yyyy-MM-dd HH:mm:ss"_q);
	auto result = u"[%1][%2] "_q
		.arg(LevelToString(entry.level))
		.arg(CategoryToString(entry.category));
	if (!entry.pluginId.isEmpty()) {
		result += u"("_q + entry.pluginId + u") "_q;
	}
	result += entry.message;
	if (!entry.stackTrace.isEmpty()) {
		result += u"\n"_q + entry.stackTrace;
	}
	return result;
}

} // namespace Plugins
