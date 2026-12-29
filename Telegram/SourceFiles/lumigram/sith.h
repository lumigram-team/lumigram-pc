/*
This file is part of Lumigram Desktop,
the unofficial desktop application for the Telegram messaging service.

For license and copyright information please follow this link:
https://github.com/lumigram-team/lumigram-pc/blob/dev/LEGAL
*/
#pragma once

#include "base/basic_types.h"
#include "data/data_msg_id.h"
#include "data/data_peer_id.h"

#include <QtCore/QRect>
#include <QtCore/QString>
#include <QtGui/QColor>

#include <vector>

class HistoryItem;
class QPainter;

namespace Lumigram::Sith {

enum class SoundMode : uchar {
	Never = 0,
	Ghost = 1,
	Always = 2,
};

struct SettingsData {
	bool enabled = false;

	bool ghostMode = false;
	bool ghostDontSendRead = true;
	bool ghostDontSendOnline = true;
	bool ghostDontSendTyping = true;
	bool ghostDontReadStories = true;
	bool ghostOfflineAfterOnline = false;
	bool ghostReadOnInteract = true;
	bool ghostScheduleMessages = false;
	SoundMode ghostSendWithoutSound = SoundMode::Never;
	bool ghostStoryAlert = true;

	bool spyMode = false;
	bool saveDeleted = false;
	bool showDeleted = false;
	bool saveEdits = true;
	bool saveForBots = true;
	bool saveReadDate = true;
	bool saveLastSeen = true;
	bool saveAttachments = true;
	QString attachmentsFolder;
	int maxFolderSize = 300;
	int maxDeletedSize = 300;

	// 0 means the active theme accent color.
	quint32 deletedIconColor = 0;
};

struct ArchiveRecord {
	PeerId peerId;
	MsgId id;
	MsgId topicId = 0;
	TimeId date = 0;
	QString text;
};

[[nodiscard]] SettingsData &Settings();
void Save();

[[nodiscard]] bool IsEnabled();
[[nodiscard]] bool IsGhostMode();
[[nodiscard]] bool IsSpyMode();
void SetGhostMode(bool enabled);
void SetSpyMode(bool enabled);
[[nodiscard]] int GhostEssentialsCount();

[[nodiscard]] bool ShouldSuppressRead();
[[nodiscard]] bool ShouldSuppressRead(PeerId peerId);
[[nodiscard]] bool ShouldSuppressTyping();
[[nodiscard]] bool ShouldSuppressOnline();
[[nodiscard]] bool ShouldSuppressStories();
[[nodiscard]] bool ShouldMarkReadOnInteract();
void ForceReadOnNextInteraction(PeerId peerId);

[[nodiscard]] bool ShouldSaveDeleted();
[[nodiscard]] bool ShouldSaveInDialog(PeerId peerId);
[[nodiscard]] bool ShouldSaveBots();
[[nodiscard]] bool ShouldShowDeleted();
[[nodiscard]] bool ShouldSaveEdits();
[[nodiscard]] bool ShouldSaveReadDate();
[[nodiscard]] bool ShouldSaveLastSeen();
[[nodiscard]] bool ShouldSaveAttachments();
[[nodiscard]] bool ShouldSendSilently();
[[nodiscard]] bool ShouldSuggestGhostForStories();
[[nodiscard]] bool ShouldUseScheduledMessages();
[[nodiscard]] bool ShouldGoOfflineAfterOnline();

// Returns true when a deleted message should stay in the current chat
// and be marked with the trash badge instead of being destroyed.
bool HandleItemDeleted(not_null<HistoryItem*> item);
void HandleItemEdited(not_null<HistoryItem*> item);
[[nodiscard]] bool IsMarkedDeleted(not_null<const HistoryItem*> item);

[[nodiscard]] QColor DeletedMarkerColor();
void PaintDeletedMarker(
	QPainter &p,
	const QRect &bubble,
	const QColor &color);

[[nodiscard]] int ArchiveCount();
[[nodiscard]] QString ArchivePath();
[[nodiscard]] QString ExportPath();
void ClearArchive();
[[nodiscard]] bool ExportArchive(const QString &path);
[[nodiscard]] bool ImportArchive(const QString &path);

} // namespace Lumigram::Sith
