/*
This file is part of Lumigram Desktop,
the unofficial desktop application for the Telegram messaging service.

For license and copyright information please follow this link:
https://github.com/lumigram-team/lumigram-pc/blob/dev/LEGAL
*/
#include "lumigram/sith.h"

#include "base/flat_set.h"
#include "data/data_peer.h"
#include "data/data_session.h"
#include "history/history.h"
#include "history/history_item.h"
#include "settings.h"
#include "styles/palette.h"

#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QFileInfo>
#include <QtCore/QJsonArray>
#include <QtCore/QJsonDocument>
#include <QtCore/QJsonObject>
#include <QtGui/QPainter>
#include <QtGui/QPainterPath>
#include <QtGui/QPen>

#include <algorithm>
#include <vector>

namespace Lumigram::Sith {
namespace {

constexpr auto kTelegramServiceId = PeerId(PeerIdHelper{ 777000ULL });
constexpr auto kMaxTextLength = 4096;
constexpr auto kRecordOverhead = 64;

SettingsData GlobalSettings;
bool GlobalSettingsLoaded = false;

bool GlobalArchiveLoaded = false;
std::vector<ArchiveRecord> GlobalDeleted;
std::vector<ArchiveRecord> GlobalEdits;

base::flat_set<PeerId> GlobalForcedReads;
base::flat_set<FullMsgId> GlobalMarkedDeleted;

[[nodiscard]] QString SettingsFilePath() {
	return cWorkingDir() + u"lumigram_sith.json"_q;
}

[[nodiscard]] QJsonObject ReadJsonObject(const QString &path) {
	auto file = QFile(path);
	if (!file.open(QIODevice::ReadOnly)) {
		return {};
	}
	const auto document = QJsonDocument::fromJson(file.readAll());
	return document.object();
}

bool WriteJson(const QString &path, const QJsonDocument &document) {
	const auto info = QFileInfo(path);
	if (!QDir().mkpath(info.absolutePath())) {
		return false;
	}
	auto file = QFile(path);
	if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
		return false;
	}
	return (file.write(document.toJson(QJsonDocument::Indented)) >= 0);
}

void LoadSettings() {
	if (GlobalSettingsLoaded || cWorkingDir().isEmpty()) {
		return;
	}
	GlobalSettingsLoaded = true;

	const auto object = ReadJsonObject(SettingsFilePath());
	if (object.isEmpty()) {
		return;
	}
	auto &s = GlobalSettings;
	const auto read = [&](const char *name, bool &value) {
		const auto i = object.constFind(QString::fromLatin1(name));
		if (i != object.constEnd()) {
			value = i->toBool(value);
		}
	};
	read("enabled", s.enabled);
	read("ghostMode", s.ghostMode);
	read("ghostDontSendRead", s.ghostDontSendRead);
	read("ghostDontSendOnline", s.ghostDontSendOnline);
	read("ghostDontSendTyping", s.ghostDontSendTyping);
	read("ghostDontReadStories", s.ghostDontReadStories);
	read("ghostOfflineAfterOnline", s.ghostOfflineAfterOnline);
	read("ghostReadOnInteract", s.ghostReadOnInteract);
	read("ghostScheduleMessages", s.ghostScheduleMessages);
	read("ghostStoryAlert", s.ghostStoryAlert);
	read("spyMode", s.spyMode);
	read("saveDeleted", s.saveDeleted);
	read("showDeleted", s.showDeleted);
	read("saveEdits", s.saveEdits);
	read("saveForBots", s.saveForBots);
	read("saveReadDate", s.saveReadDate);
	read("saveLastSeen", s.saveLastSeen);
	read("saveAttachments", s.saveAttachments);

	s.ghostSendWithoutSound = SoundMode(std::clamp(
		object.value(u"ghostSendWithoutSound"_q).toInt(
			int(s.ghostSendWithoutSound)),
		int(SoundMode::Never),
		int(SoundMode::Always)));

	s.attachmentsFolder = object.value(
		u"attachmentsFolder"_q).toString(s.attachmentsFolder);
	s.maxFolderSize = object.value(
		u"maxFolderSize"_q).toInt(s.maxFolderSize);
	s.maxDeletedSize = object.value(
		u"maxDeletedSize"_q).toInt(s.maxDeletedSize);
	s.deletedIconColor = quint32(object.value(
		u"deletedIconColor"_q).toInteger(s.deletedIconColor));
}

void SaveSettings() {
	auto object = QJsonObject();
	const auto &s = GlobalSettings;
	object.insert(u"enabled"_q, s.enabled);
	object.insert(u"ghostMode"_q, s.ghostMode);
	object.insert(u"ghostDontSendRead"_q, s.ghostDontSendRead);
	object.insert(u"ghostDontSendOnline"_q, s.ghostDontSendOnline);
	object.insert(u"ghostDontSendTyping"_q, s.ghostDontSendTyping);
	object.insert(u"ghostDontReadStories"_q, s.ghostDontReadStories);
	object.insert(u"ghostOfflineAfterOnline"_q, s.ghostOfflineAfterOnline);
	object.insert(u"ghostReadOnInteract"_q, s.ghostReadOnInteract);
	object.insert(u"ghostScheduleMessages"_q, s.ghostScheduleMessages);
	object.insert(u"ghostSendWithoutSound"_q, int(s.ghostSendWithoutSound));
	object.insert(u"ghostStoryAlert"_q, s.ghostStoryAlert);
	object.insert(u"spyMode"_q, s.spyMode);
	object.insert(u"saveDeleted"_q, s.saveDeleted);
	object.insert(u"showDeleted"_q, s.showDeleted);
	object.insert(u"saveEdits"_q, s.saveEdits);
	object.insert(u"saveForBots"_q, s.saveForBots);
	object.insert(u"saveReadDate"_q, s.saveReadDate);
	object.insert(u"saveLastSeen"_q, s.saveLastSeen);
	object.insert(u"saveAttachments"_q, s.saveAttachments);
	object.insert(u"attachmentsFolder"_q, s.attachmentsFolder);
	object.insert(u"maxFolderSize"_q, s.maxFolderSize);
	object.insert(u"maxDeletedSize"_q, s.maxDeletedSize);
	object.insert(u"deletedIconColor"_q, qint64(s.deletedIconColor));

	WriteJson(SettingsFilePath(), QJsonDocument(object));
}

[[nodiscard]] QJsonObject RecordToJson(const ArchiveRecord &record) {
	auto result = QJsonObject();
	result.insert(u"peer"_q, qint64(record.peerId.value));
	result.insert(u"msg"_q, qint64(record.id.bare));
	result.insert(u"topic"_q, qint64(record.topicId.bare));
	result.insert(u"date"_q, int(record.date));
	result.insert(u"text"_q, record.text);
	return result;
}

[[nodiscard]] ArchiveRecord RecordFromJson(const QJsonObject &object) {
	auto result = ArchiveRecord();
	result.peerId = PeerId(PeerIdHelper{
		BareId(object.value(u"peer"_q).toInteger()) });
	result.id = MsgId(object.value(u"msg"_q).toInteger());
	result.topicId = MsgId(object.value(u"topic"_q).toInteger());
	result.date = TimeId(object.value(u"date"_q).toInt());
	result.text = object.value(u"text"_q).toString();
	return result;
}

void LoadArchive() {
	if (GlobalArchiveLoaded || cWorkingDir().isEmpty()) {
		return;
	}
	GlobalArchiveLoaded = true;

	const auto object = ReadJsonObject(ArchivePath());
	const auto read = [&](const char *name, std::vector<ArchiveRecord> &to) {
		const auto values = object.value(QString::fromLatin1(name)).toArray();
		to.reserve(values.size());
		for (const auto &value : values) {
			to.push_back(RecordFromJson(value.toObject()));
		}
	};
	read("deleted", GlobalDeleted);
	read("edits", GlobalEdits);
}

void SaveArchive() {
	auto object = QJsonObject();
	const auto write = [&](const char *name, const std::vector<ArchiveRecord> &from) {
		auto values = QJsonArray();
		for (const auto &record : from) {
			values.append(RecordToJson(record));
		}
		object.insert(QString::fromLatin1(name), values);
	};
	write("deleted", GlobalDeleted);
	write("edits", GlobalEdits);

	WriteJson(ArchivePath(), QJsonDocument(object));
}

[[nodiscard]] int RecordCost(const ArchiveRecord &record) {
	return int(record.text.toUtf8().size()) + kRecordOverhead;
}

void TrimDeleted() {
	const auto limit = Settings().maxDeletedSize;
	if (limit <= 0) {
		return;
	}
	const auto maxBytes = qint64(limit) * 1024LL * 1024LL;
	auto total = qint64(0);
	for (const auto &record : GlobalDeleted) {
		total += RecordCost(record);
	}
	while (total > maxBytes && !GlobalDeleted.empty()) {
		total -= RecordCost(GlobalDeleted.front());
		GlobalDeleted.erase(GlobalDeleted.begin());
	}
}

void AddDeleted(not_null<HistoryItem*> item) {
	const auto &id = item->fullId();
	for (auto &record : GlobalDeleted) {
		if (record.peerId == id.peer && record.id == id.msg) {
			record.text = item->originalText().text.left(kMaxTextLength);
			record.date = item->date();
			return;
		}
	}
	GlobalDeleted.push_back({
		.peerId = id.peer,
		.id = id.msg,
		.topicId = item->topicRootId(),
		.date = item->date(),
		.text = item->originalText().text.left(kMaxTextLength),
	});
	TrimDeleted();
	SaveArchive();
}

void AddEdited(not_null<HistoryItem*> item) {
	const auto &id = item->fullId();
	GlobalEdits.push_back({
		.peerId = id.peer,
		.id = id.msg,
		.topicId = item->topicRootId(),
		.date = item->date(),
		.text = item->originalText().text.left(kMaxTextLength),
	});
	if (GlobalEdits.size() > 5000) {
		GlobalEdits.erase(
			GlobalEdits.begin(),
			GlobalEdits.begin() + (GlobalEdits.size() - 5000));
	}
	SaveArchive();
}

} // namespace

SettingsData &Settings() {
	LoadSettings();
	return GlobalSettings;
}

void Save() {
	LoadSettings();
	SaveSettings();
}

bool IsEnabled() {
	return Settings().enabled;
}

bool IsGhostMode() {
	const auto &s = Settings();
	return s.enabled && s.ghostMode;
}

bool IsSpyMode() {
	const auto &s = Settings();
	return s.enabled && s.spyMode;
}

void SetGhostMode(bool enabled) {
	auto &s = Settings();
	if (enabled) {
		s.ghostDontSendRead = true;
		s.ghostDontSendOnline = true;
		s.ghostDontSendTyping = true;
		s.ghostDontReadStories = true;
		s.ghostOfflineAfterOnline = true;
	} else {
		s.ghostDontSendRead = false;
		s.ghostDontSendOnline = false;
		s.ghostDontSendTyping = false;
		s.ghostDontReadStories = false;
		s.ghostOfflineAfterOnline = false;
	}
	s.ghostMode = enabled;
	Save();
}

void SetSpyMode(bool enabled) {
	auto &s = Settings();
	s.spyMode = enabled;
	if (enabled) {
		s.saveDeleted = true;
	}
	Save();
}

int GhostEssentialsCount() {
	const auto &s = Settings();
	auto result = 0;
	result += s.ghostDontSendRead ? 1 : 0;
	result += s.ghostDontSendOnline ? 1 : 0;
	result += s.ghostDontSendTyping ? 1 : 0;
	result += s.ghostDontReadStories ? 1 : 0;
	result += s.ghostOfflineAfterOnline ? 1 : 0;
	return result;
}

bool ShouldSuppressRead() {
	return IsSpyMode() || (IsGhostMode() && Settings().ghostDontSendRead);
}

bool ShouldSuppressRead(PeerId peerId) {
	if (!ShouldSuppressRead()) {
		return false;
	}
	if (GlobalForcedReads.contains(peerId)) {
		GlobalForcedReads.remove(peerId);
		return false;
	}
	return true;
}

bool ShouldSuppressTyping() {
	return IsGhostMode() && Settings().ghostDontSendTyping;
}

bool ShouldSuppressOnline() {
	return IsGhostMode() && Settings().ghostDontSendOnline;
}

bool ShouldSuppressStories() {
	return IsGhostMode() && Settings().ghostDontReadStories;
}

bool ShouldMarkReadOnInteract() {
	return IsGhostMode() && Settings().ghostReadOnInteract;
}

void ForceReadOnNextInteraction(PeerId peerId) {
	if (ShouldMarkReadOnInteract()) {
		GlobalForcedReads.emplace(peerId);
	}
}

bool ShouldSaveDeleted() {
	return IsSpyMode() && Settings().saveDeleted;
}

bool ShouldSaveInDialog(PeerId peerId) {
	if (!ShouldSaveDeleted()) {
		return false;
	}
	return (peerId != kTelegramServiceId) || Settings().saveForBots;
}

bool ShouldSaveBots() {
	return IsSpyMode() && Settings().saveForBots;
}

bool ShouldShowDeleted() {
	return IsEnabled() && Settings().showDeleted;
}

bool ShouldSaveEdits() {
	return IsSpyMode() && Settings().saveEdits;
}

bool ShouldSaveReadDate() {
	return IsSpyMode() && Settings().saveReadDate;
}

bool ShouldSaveLastSeen() {
	return IsSpyMode() && Settings().saveLastSeen;
}

bool ShouldSaveAttachments() {
	return IsSpyMode() && Settings().saveAttachments;
}

bool ShouldSendSilently() {
	const auto &s = Settings();
	return (s.ghostSendWithoutSound == SoundMode::Always)
		? s.enabled
		: (s.ghostSendWithoutSound == SoundMode::Ghost)
		? IsGhostMode()
		: false;
}

bool ShouldSuggestGhostForStories() {
	const auto &s = Settings();
	return s.enabled && !s.ghostMode && s.ghostStoryAlert;
}

bool ShouldUseScheduledMessages() {
	return IsGhostMode() && Settings().ghostScheduleMessages;
}

bool ShouldGoOfflineAfterOnline() {
	return IsGhostMode() && Settings().ghostOfflineAfterOnline;
}

bool HandleItemDeleted(not_null<HistoryItem*> item) {
	if (!IsEnabled()) {
		return false;
	}
	const auto peerId = item->history()->peer->id;
	if (ShouldSaveDeleted() && ShouldSaveInDialog(peerId)) {
		AddDeleted(item);
	}
	if (!ShouldShowDeleted()) {
		return false;
	}
	GlobalMarkedDeleted.emplace(item->fullId());
	item->history()->owner().requestItemRepaint(item);
	return true;
}

void HandleItemEdited(not_null<HistoryItem*> item) {
	if (!ShouldSaveEdits()) {
		return;
	}
	AddEdited(item);
}

bool IsMarkedDeleted(not_null<const HistoryItem*> item) {
	return IsEnabled() && GlobalMarkedDeleted.contains(item->fullId());
}

QColor DeletedMarkerColor() {
	const auto color = Settings().deletedIconColor;
	return color ? QColor::fromRgba(QRgb(color)) : st::windowBgActive->c;
}

void PaintDeletedMarker(
		QPainter &p,
		const QRect &bubble,
		const QColor &color) {
	if (bubble.isEmpty() || !color.isValid()) {
		return;
	}
	const auto size = 18;
	const auto margin = 4;
	const auto rect = QRect(
		bubble.x() + bubble.width() - size - margin,
		bubble.y() + margin,
		size,
		size);

	auto background = color;
	background.setAlpha(38);

	auto pen = QPen(color);
	pen.setWidthF(1.4);
	pen.setCapStyle(Qt::RoundCap);

	p.save();
	p.setRenderHint(QPainter::Antialiasing, true);
	p.setPen(Qt::NoPen);
	p.setBrush(background);
	p.drawRoundedRect(rect, 5, 5);

	p.setPen(pen);
	p.setBrush(Qt::NoBrush);
	const auto left = rect.x() + 5;
	const auto top = rect.y() + 5;
	const auto right = rect.right() - 4;
	const auto bottom = rect.bottom() - 4;
	p.drawLine(QPointF(left - 1, top + 2), QPointF(right + 1, top + 2));
	p.drawLine(QPointF(left + 2, top), QPointF(right - 2, top));
	auto body = QPainterPath();
	body.moveTo(left + 1, top + 4);
	body.lineTo(left + 2, bottom);
	body.lineTo(right, bottom);
	body.lineTo(right + 1, top + 4);
	p.drawPath(body);
	p.drawLine(QPointF(left + 5, top + 6), QPointF(left + 6, bottom - 2));
	p.drawLine(QPointF(right - 3, top + 6), QPointF(right - 4, bottom - 2));
	p.restore();
}

int ArchiveCount() {
	LoadArchive();
	return int(GlobalDeleted.size());
}

QString ArchivePath() {
	return cWorkingDir() + u"lumigram_sith_archive.json"_q;
}

QString ExportPath() {
	return cWorkingDir() + u"lumigram_sith_export.json"_q;
}

void ClearArchive() {
	GlobalDeleted.clear();
	GlobalEdits.clear();
	SaveArchive();
}

bool ExportArchive(const QString &path) {
	LoadArchive();
	auto object = QJsonObject();
	auto deleted = QJsonArray();
	auto edits = QJsonArray();
	for (const auto &record : GlobalDeleted) {
		deleted.append(RecordToJson(record));
	}
	for (const auto &record : GlobalEdits) {
		edits.append(RecordToJson(record));
	}
	object.insert(u"deleted"_q, deleted);
	object.insert(u"edits"_q, edits);
	object.insert(u"version"_q, 1);
	return WriteJson(path, QJsonDocument(object));
}

bool ImportArchive(const QString &path) {
	const auto object = ReadJsonObject(path);
	if (object.isEmpty()) {
		return false;
	}
	auto deleted = std::vector<ArchiveRecord>();
	auto edits = std::vector<ArchiveRecord>();
	const auto read = [&](const char *name, std::vector<ArchiveRecord> &to) {
		const auto values = object.value(QString::fromLatin1(name)).toArray();
		to.reserve(values.size());
		for (const auto &value : values) {
			to.push_back(RecordFromJson(value.toObject()));
		}
	};
	read("deleted", deleted);
	read("edits", edits);
	if (deleted.empty() && edits.empty()) {
		return false;
	}
	GlobalDeleted = std::move(deleted);
	GlobalEdits = std::move(edits);
	GlobalArchiveLoaded = true;
	SaveArchive();
	return true;
}

} // namespace Lumigram::Sith
