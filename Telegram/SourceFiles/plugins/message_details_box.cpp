#include "plugins/message_details_box.h"

#include "history/history.h"
#include "history/history_item.h"
#include "history/history_item_components.h"
#include "ui/widgets/labels.h"
#include "ui/widgets/scroll_area.h"
#include "ui/layers/box_content.h"
#include "data/data_peer.h"
#include "data/data_user.h"
#include "data/data_chat.h"
#include "data/data_channel.h"
#include "data/data_document.h"
#include "data/data_photo.h"
#include "data/data_media_types.h"
#include "lang/lang_keys.h"
#include "styles/style_layers.h"
#include "styles/style_boxes.h"

#include <QtWidgets/QVBoxLayout>
#include <QtCore/QDateTime>

namespace Plugins {

MessageDetailsBox::MessageDetailsBox(
	QWidget*,
	not_null<HistoryItem*> item,
	not_null<Window::SessionController*> controller)
: _item(item)
, _controller(controller) {
}

void MessageDetailsBox::addField(
		not_null<QVBoxLayout*> layout,
		const QString &label,
		const QString &value,
		bool copyable) {
	auto row = object_ptr<Ui::RpWidget>(this);
	auto labelWidget = Ui::CreateChild<Ui::FlatLabel>(
		row.data(),
		label,
		st::boxLabel);
	auto valueWidget = Ui::CreateChild<Ui::FlatLabel>(
		row.data(),
		value.isEmpty() ? QString("—") : value,
		st::boxLabel);

	const auto height = st::boxLabel.style.font->height * 2
		+ st::boxPadding.top()
		+ st::boxPadding.bottom();

	row->resize(st::boxWideWidth, height);
	labelWidget->resizeToWidth(st::boxWideWidth - st::boxPadding.left() * 2);
	valueWidget->resizeToWidth(st::boxWideWidth - st::boxPadding.left() * 2);

	labelWidget->move(st::boxPadding.left(), st::boxPadding.top());
	valueWidget->move(
		st::boxPadding.left(),
		st::boxPadding.top() + st::boxLabel.style.font->height + 2);

	if (copyable) {
		valueWidget->setSelectable(true);
	}

	layout->addWidget(row.data());
	row.release();
}

void MessageDetailsBox::prepare() {
	setTitle("Message Details");

	const auto peer = _item->history()->peer;
	const auto msgId = _item->id;
	const auto peerId = peer->id.value;

	auto inner = setInnerWidget(
		object_ptr<Ui::RpWidget>(this),
		st::boxScroll);
	auto layout = Ui::CreateChild<QVBoxLayout>(inner.data());
	layout->setContentsMargins(
		st::boxPadding.left(),
		st::boxPadding.top(),
		st::boxPadding.right(),
		st::boxPadding.bottom());
	layout->setSpacing(st::boxPadding.bottom());

	addField(layout, "Message ID", QString::number(msgId.bare), true);
	addField(layout, "Peer ID", QString::number(peerId), true);

	auto peerType = QString("Unknown");
	if (peer->isUser()) {
		peerType = "User";
	} else if (peer->isChat()) {
		peerType = "Group";
	} else if (peer->isChannel()) {
		peerType = peer->asChannel()->isMegagroup()
			? "Supergroup"
			: "Channel";
	}
	addField(layout, "Peer Type", peerType);

	addField(layout, "Date",
		QDateTime::fromSecsSinceEpoch(_item->date()).toString(
			"yyyy-MM-dd HH:mm:ss"),
		true);
	addField(layout, "Date (Unix)", QString::number(_item->date()), true);

	if (const auto edited = _item->Get<HistoryMessageEdited>()) {
		addField(layout, "Edit Date",
			QDateTime::fromSecsSinceEpoch(edited->date).toString(
				"yyyy-MM-dd HH:mm:ss"),
			true);
		addField(layout, "Edit Date (Unix)",
			QString::number(edited->date),
			true);
	}

	addField(layout, "Views", QString::number(_item->viewsCount()));
	addField(layout, "Replies", QString::number(_item->repliesCount()));

	if (const auto author = _item->author()) {
		addField(layout, "Author ID", QString::number(author->id.value), true);
	}

	if (_item->groupId()) {
		addField(layout, "Group ID",
			QString::number(_item->groupId().value),
			true);
	}

	addField(layout, "Pinned", _item->isPinned() ? "Yes" : "No");
	addField(layout, "Mentioned", _item->mentionsMe() ? "Yes" : "No");

	if (const auto media = _item->media()) {
		if (const auto doc = media->document()) {
			addField(layout, "Media", "Document");
			addField(layout, "Document ID", QString::number(doc->id), true);
			addField(layout, "File Size",
				QString::number(doc->size) + " bytes");
			addField(layout, "MIME Type", doc->mimeString());
		} else if (const auto photo = media->photo()) {
			addField(layout, "Media", "Photo");
			addField(layout, "Photo ID", QString::number(photo->id), true);
		} else if (media->webpage()) {
			addField(layout, "Media", "Web page");
		}
	}

	addField(layout, "Full ID",
		QString::number(peerId) + "_" + QString::number(msgId.bare),
		true);

	if (!_item->reactions().empty()) {
		addField(layout, "Has Reactions", "Yes");
	}

	const auto height = std::min(
		layout->sizeHint().height() + st::boxPadding.bottom() * 2,
		st::boxMaxListHeight);
	setDimensions(st::boxWideWidth, height);

	addButton(tr::lng_close(), [=] { closeBox(); });
}

} // namespace Plugins
