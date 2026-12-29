#include "plugins/dev_tools.h"
#include "plugins/message_details_box.h"

#include "ui/widgets/popup_menu.h"
#include "ui/toast/toast.h"
#include "window/window_session_controller.h"
#include "data/data_peer.h"
#include "data/data_user.h"
#include "data/data_chat.h"
#include "data/data_channel.h"
#include "data/data_document.h"
#include "data/data_photo.h"
#include "data/data_media_types.h"
#include "history/history.h"
#include "history/history_item.h"
#include "history/history_item_components.h"
#include "ui/layers/generic_box.h"
#include "core/application.h"
#include "styles/style_menu_icons.h"

#include <QtGui/QGuiApplication>
#include <QtGui/QClipboard>
#include <QtCore/QJsonDocument>
#include <QtCore/QJsonObject>
#include <QtCore/QJsonArray>
#include <QtCore/QDateTime>

namespace Plugins {
namespace DevTools {
namespace {

void copyText(const QString &text, const QString &feedback) {
	QGuiApplication::clipboard()->setText(text);
	if (!feedback.isEmpty()) {
		Q_UNUSED(feedback);
	}
}

QString buildMessageJson(not_null<HistoryItem*> item) {
	auto obj = QJsonObject();
	const auto peer = item->history()->peer;

	obj["message_id"] = item->id.bare;
	obj["peer_id"] = static_cast<qint64>(peer->id.value);

	if (peer->isUser()) {
		obj["peer_type"] = QString("user");
		obj["user_id"] = static_cast<qint64>(peer->asUser()->id.value);
	} else if (peer->isChat()) {
		obj["peer_type"] = QString("chat");
		obj["chat_id"] = static_cast<qint64>(peer->asChat()->id.value);
	} else if (peer->isChannel()) {
		obj["peer_type"] = QString("channel");
		obj["channel_id"] = static_cast<qint64>(peer->asChannel()->id.value);
	}

	obj["date"] = QDateTime::fromSecsSinceEpoch(item->date()).toString(Qt::ISODate);
	obj["date_unix"] = item->date();
	if (const auto edited = item->Get<HistoryMessageEdited>()) {
		obj["is_edited"] = true;
		obj["edit_date"] = QDateTime::fromSecsSinceEpoch(
			edited->date).toString(Qt::ISODate);
	} else {
		obj["is_edited"] = false;
	}

	obj["has_replies"] = item->repliesCount() > 0;
	obj["replies_count"] = item->repliesCount();

	obj["views"] = item->viewsCount();

	if (const auto media = item->media()) {
		auto mediaObj = QJsonObject();
		if (const auto doc = media->document()) {
			mediaObj["type"] = QString("document");
			mediaObj["document_id"] = static_cast<qint64>(doc->id);
			mediaObj["file_size"] = static_cast<qint64>(doc->size);
			mediaObj["mime_type"] = QString(doc->mimeString());
		} else if (const auto photo = media->photo()) {
			mediaObj["type"] = QString("photo");
			mediaObj["photo_id"] = static_cast<qint64>(photo->id);
		} else if (media->webpage()) {
			mediaObj["type"] = QString("webpage");
		}
		obj["media"] = mediaObj;
	}

	obj["group_id"] = item->groupId()
		? static_cast<qint64>(item->groupId().value)
		: QJsonValue::Null;
	obj["is_pinned"] = item->isPinned();
	obj["is_mentioned"] = item->mentionsMe();
	obj["has_reactions"] = !item->reactions().empty();
	obj["ttl_until"] = item->ttlDestroyAt();

	const auto postAuthor = item->author();
	obj["from_id"] = postAuthor
		? static_cast<qint64>(postAuthor->id.value)
		: QJsonValue::Null;

	return QString::fromUtf8(QJsonDocument(obj).toJson(QJsonDocument::Indented));
}

} // namespace

void AddContextMenuItems(
		not_null<Ui::PopupMenu*> menu,
		not_null<HistoryItem*> item,
		not_null<Window::SessionController*> controller) {
	const auto peer = item->history()->peer;
	const auto msgId = item->id;
	const auto peerId = peer->id.value;
	const auto rawJson = buildMessageJson(item);

	menu->addAction("Details", [=] {
		ShowDetails(item, controller);
	});

	menu->addSeparator();

	menu->addAction("Copy Message ID", [=] {
		copyText(QString::number(msgId.bare), "Message ID copied");
	});
	menu->addAction("Copy Peer ID", [=] {
		copyText(QString::number(peerId), "Peer ID copied");
	});
	menu->addAction("Copy Full ID (peer_msg)", [=] {
		copyText(QString::number(peerId) + "_" + QString::number(msgId.bare), "Full ID copied");
	});

	if (peer->isUser()) {
		menu->addAction("Copy User ID", [user = peer->asUser()] {
			copyText(QString::number(user->id.value), "User ID copied");
		});
	} else if (peer->isChat()) {
		menu->addAction("Copy Chat ID", [chat = peer->asChat()] {
			copyText(QString::number(chat->id.value), "Chat ID copied");
		});
	} else if (peer->isChannel()) {
		menu->addAction("Copy Channel ID", [channel = peer->asChannel()] {
			copyText(QString::number(channel->id.value), "Channel ID copied");
		});
	}


	if (const auto media = item->media()) {
		if (const auto doc = media->document()) {
			menu->addAction("Copy Document ID", [=] {
				copyText(QString::number(doc->id), "Document ID copied");
			});
		}
		if (const auto photo = media->photo()) {
			menu->addAction("Copy Photo ID", [=] {
				copyText(QString::number(photo->id), "Photo ID copied");
			});
		}
	}

	if (item->groupId()) {
		menu->addAction("Copy Group ID", [=] {
			copyText(QString::number(item->groupId().value), "Group ID copied");
		});
	}

	menu->addSeparator();

	menu->addAction("Copy Message JSON", [=] {
		copyText(rawJson, "Message JSON copied to clipboard");
	});
}

void ShowDetails(
		not_null<HistoryItem*> item,
		not_null<Window::SessionController*> controller) {
	controller->uiShow()->show(Box<MessageDetailsBox>(item, controller));
}

} // namespace DevTools
} // namespace Plugins
