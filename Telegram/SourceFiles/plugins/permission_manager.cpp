#include "plugins/permission_manager.h"
#include "base/basic_types.h"
#include "plugins/lumigram_core_ffi.h"

#include <QtCore/QJsonDocument>
#include <QtCore/QJsonArray>
#include <QtCore/QDebug>

namespace Plugins {

namespace {

const auto kPermissions = {
	PermissionManager::PermissionInfo{ u"telegram.read_messages"_q,		u"Read Messages"_q,		u"Read any messages in any chats"_q,		PermissionManager::Level::Normal },
	PermissionManager::PermissionInfo{ u"telegram.send_messages"_q,		u"Send Messages"_q,		u"Send messages on your behalf"_q,			PermissionManager::Level::Normal },
	PermissionManager::PermissionInfo{ u"telegram.read_contacts"_q,		u"Read Contacts"_q,		u"Read your contact list"_q,				PermissionManager::Level::Normal },
	PermissionManager::PermissionInfo{ u"telegram.modify_chats"_q,		u"Modify Chats"_q,		u"Create, delete, and modify chats"_q,		PermissionManager::Level::Sensitive },
	PermissionManager::PermissionInfo{ u"telegram.call"_q,				u"Make Calls"_q,		u"Initiate voice and video calls"_q,		PermissionManager::Level::Normal },
	PermissionManager::PermissionInfo{ u"telegram.read_stories"_q,		u"Read Stories"_q,		u"View stories"_q,							PermissionManager::Level::Normal },
	PermissionManager::PermissionInfo{ u"telegram.delete_messages"_q,	u"Delete Messages"_q,	u"Delete your or others' messages"_q,		PermissionManager::Level::Sensitive },
	PermissionManager::PermissionInfo{ u"lumigram.ghost_mode"_q,		u"Ghost Mode"_q,		u"Hide online, typing, and read status"_q,	PermissionManager::Level::Normal },
	PermissionManager::PermissionInfo{ u"lumigram.spy_mode"_q,			u"Spy Mode"_q,			u"Save deleted messages, log calls"_q,		PermissionManager::Level::Sensitive },
	PermissionManager::PermissionInfo{ u"lumigram.secret_storage"_q,	u"Secret Storage"_q,	u"Read/write encrypted secure vault"_q,		PermissionManager::Level::Sensitive },
	PermissionManager::PermissionInfo{ u"lumigram.external_network"_q,	u"External Network"_q,	u"Use own network connections (Tor, VPN)"_q, PermissionManager::Level::Sensitive },
};

} // namespace

auto PermissionManager::Instance() -> PermissionManager & {
	static PermissionManager instance;
	return instance;
}

PermissionManager::~PermissionManager() {
	if (_rust) {
		lumigram_permissions_free(_rust);
		_rust = nullptr;
	}
}

void PermissionManager::initialize(const QString &dataDir) {
	if (_rust) {
		lumigram_permissions_free(_rust);
		_rust = nullptr;
	}
	auto dir = dataDir.toUtf8();
	_rust = lumigram_permissions_new(dir.constData());
}

bool PermissionManager::isGranted(const QString &pluginId, const QString &permissionId) const {
	if (!_rust) {
		return false;
	}
	auto plugin = pluginId.toUtf8();
	auto permission = permissionId.toUtf8();
	return lumigram_permissions_is_granted(
		_rust,
		plugin.constData(),
		permission.constData());
}

void PermissionManager::grant(const QString &pluginId, const QString &permissionId) {
	if (!_rust) {
		return;
	}
	auto plugin = pluginId.toUtf8();
	auto permission = permissionId.toUtf8();
	lumigram_permissions_grant(_rust, plugin.constData(), permission.constData());
}

void PermissionManager::revoke(const QString &pluginId, const QString &permissionId) {
	if (!_rust) {
		return;
	}
	auto plugin = pluginId.toUtf8();
	auto permission = permissionId.toUtf8();
	lumigram_permissions_revoke(_rust, plugin.constData(), permission.constData());
}

void PermissionManager::revokeAll(const QString &pluginId) {
	if (!_rust) {
		return;
	}
	auto plugin = pluginId.toUtf8();
	lumigram_permissions_revoke_all(_rust, plugin.constData());
}

auto PermissionManager::getGrantedPermissions(const QString &pluginId) const -> QSet<QString> {
	auto result = QSet<QString>();
	if (!_rust) {
		return result;
	}
	auto plugin = pluginId.toUtf8();
	auto ptr = lumigram_permissions_get_granted_json(_rust, plugin.constData());
	if (!ptr) {
		return result;
	}
	auto json = QByteArray(ptr);
	lumigram_core_string_free(ptr);
	auto doc = QJsonDocument::fromJson(json);
	for (const auto &v : doc.array()) {
		result.insert(v.toString());
	}
	return result;
}

auto PermissionManager::GetInfo(const QString &permissionId) -> const PermissionInfo * {
	for (const auto &p : kPermissions) {
		if (p.id == permissionId) {
			return &p;
		}
	}
	return nullptr;
}

auto PermissionManager::GetRegistry() -> const QMap<QString, PermissionInfo> & {
	static auto registry = [] {
		auto map = QMap<QString, PermissionInfo>();
		for (const auto &p : kPermissions) {
			map[p.id] = p;
		}
		return map;
	}();
	return registry;
}

auto PermissionManager::IsNormal(const QString &permissionId) -> bool {
	auto info = GetInfo(permissionId);
	return info && info->level == Level::Normal;
}

} // namespace Plugins
