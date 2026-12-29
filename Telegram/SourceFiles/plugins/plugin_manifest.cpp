#include "plugins/plugin_manifest.h"
#include "base/basic_types.h"
#include "plugins/lumigram_core_ffi.h"

#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QFileInfo>
#include <QtCore/QJsonDocument>
#include <QtCore/QJsonObject>
#include <QtCore/QJsonArray>
#include <QtCore/QDebug>

#include <memory>

namespace Plugins {

namespace {

auto ParseNormalizedManifest(const QByteArray &json, const QString &defaultId) -> PluginManifest {
	auto manifest = PluginManifest();
	auto doc = QJsonDocument::fromJson(json);
	if (doc.isNull() || !doc.isObject()) {
		return manifest;
	}
	auto root = doc.object();

	manifest.id = root.value(u"id"_q).toString(defaultId);
	manifest.name = root.value(u"name"_q).toString(manifest.id);
	manifest.version = root.value(u"version"_q).toString(u"0.0.0"_q);
	manifest.author = root.value(u"author"_q).toString();
	manifest.description = root.value(u"description"_q).toString();
	manifest.minSdk = root.value(u"min_sdk"_q).toInt(26);
	manifest.minLumigramVersion = root.value(u"min_lumigram_version"_q).toString(u"1.0.0"_q);

	auto typeStr = root.value(u"type"_q).toString(u"cpp"_q);
	manifest.type = (typeStr == u"python"_q) ? PluginManifest::Type::Python : PluginManifest::Type::Cpp;

	manifest.entryPoint = root.value(u"entrypoint"_q).toString();
	if (manifest.entryPoint.isEmpty()) {
		manifest.entryPoint = root.value(u"entry_point"_q).toString(u"plugin:Plugin"_q);
	}
	manifest.cppLibrary = root.value(u"cpp_library"_q).toString();
	manifest.requirementsFile = root.value(u"requirements"_q).toString();
	manifest.priority = root.value(u"priority"_q).toInt(0);
	manifest.signer = root.value(u"signer"_q).toString();
	manifest.signatureAlgorithm = root.value(u"signature_algo"_q).toString();

	auto parseStrArray = [&](const QString &key) {
		auto list = QStringList();
		auto arr = root.value(key).toArray();
		for (const auto &v : arr) {
			auto s = v.toString().trimmed();
			if (!s.isEmpty()) {
				list.append(s);
			}
		}
		return list;
	};

	manifest.permissions = parseStrArray(u"permissions"_q);
	manifest.optionalPermissions = parseStrArray(u"optional_permissions"_q);
	manifest.modules = parseStrArray(u"modules"_q);

	manifest.pythonRequirements = parseStrArray(u"python_requirements"_q);

	return manifest;
}

auto TakeCoreString(char *ptr) -> QByteArray {
	if (!ptr) {
		return QByteArray();
	}
	auto result = QByteArray(ptr);
	lumigram_core_string_free(ptr);
	return result;
}

} // namespace

auto PluginManifest::FromJson(const QByteArray &json, const QString &defaultId) -> PluginManifest {
	const auto defaultIdUtf8 = defaultId.toUtf8();
	const auto normalized = TakeCoreString(lumigram_manifest_parse_json(
		json.constData(),
		defaultIdUtf8.constData()));
	if (normalized.isEmpty()) {
		return PluginManifest();
	}
	return ParseNormalizedManifest(normalized, defaultId);
}

auto PluginManifest::FromJsonFile(const QString &path) -> PluginManifest {
	QFile file(path);
	if (!file.open(QIODevice::ReadOnly)) {
		return PluginManifest();
	}
	auto defaultId = QFileInfo(path).completeBaseName();
	return FromJson(file.readAll(), defaultId);
}

auto PluginArchiveParser::IsPluginFile(const QString &path) -> bool {
	static const QStringList extensions = {
		u".plugin"_q, u".lplug"_q, u".explug"_q, u".zip"_q
	};
	auto lower = path.toLower();
	for (const auto &ext : extensions) {
		if (lower.endsWith(ext)) {
			return true;
		}
	}
	return false;
}

auto PluginArchiveParser::ParseManifest(const QString &archivePath) -> std::shared_ptr<PluginManifest> {
	const auto pathUtf8 = archivePath.toUtf8();
	const auto normalized = TakeCoreString(lumigram_archive_parse_manifest(pathUtf8.constData()));
	if (normalized.isEmpty()) {
		return nullptr;
	}
	auto manifest = PluginManifest::FromJson(normalized, QFileInfo(archivePath).completeBaseName());
	return std::make_shared<PluginManifest>(std::move(manifest));
}

} // namespace Plugins
