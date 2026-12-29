/*
This file is part of Lumigram Desktop,
the unofficial desktop application for the Telegram messaging service.

For license and copyright information please follow this link:
https://github.com/lumigram-team/lumigram-pc/blob/dev/LEGAL
*/
#include "settings/sections/settings_sith.h"

#include "lang/lang_keys.h"
#include "lumigram/sith.h"
#include "settings/settings_builder.h"
#include "settings/settings_common.h"
#include "settings/settings_common_session.h"
#include "settings/sections/settings_main.h"
#include "ui/boxes/confirm_box.h"
#include "ui/vertical_list.h"
#include "ui/widgets/buttons.h"
#include "ui/wrap/vertical_layout.h"
#include "window/window_session_controller.h"
#include "styles/style_settings.h"
#include "styles/style_menu_icons.h"

#include <QtCore/QDir>
#include <QtCore/QFileInfo>

#include <array>

namespace Settings {
namespace {

using namespace Builder;

constexpr auto kTrashColors = std::array<quint32, 9>{
	0x00000000,
	0xFFE5484D,
	0xFFF57C00,
	0xFFF2C14E,
	0xFF3FB950,
	0xFF39C5CF,
	0xFF4C8DFF,
	0xFFA371F7,
	0xFF8B8B8B,
};

constexpr auto kArchiveSizes = std::array<int, 6>{
	100,
	300,
	1024,
	2048,
	5120,
	0,
};

constexpr auto kFolderSizes = std::array<int, 6>{
	300,
	1024,
	2048,
	5120,
	16384,
	0,
};

[[nodiscard]] int TrashColorIndex(quint32 color) {
	for (auto i = 0; i != int(kTrashColors.size()); ++i) {
		if (kTrashColors[i] == color) {
			return i;
		}
	}
	return 0;
}

[[nodiscard]] QString ColorName(quint32 color) {
	switch (TrashColorIndex(color)) {
	case 1: return tr::lng_sith_color_red(tr::now);
	case 2: return tr::lng_sith_color_orange(tr::now);
	case 3: return tr::lng_sith_color_yellow(tr::now);
	case 4: return tr::lng_sith_color_green(tr::now);
	case 5: return tr::lng_sith_color_cyan(tr::now);
	case 6: return tr::lng_sith_color_blue(tr::now);
	case 7: return tr::lng_sith_color_purple(tr::now);
	case 8: return tr::lng_sith_color_gray(tr::now);
	default: return tr::lng_sith_color_accent(tr::now);
	}
}

[[nodiscard]] QString SizeName(int megabytes) {
	if (megabytes <= 0) {
		return tr::lng_sith_size_no_limit(tr::now);
	} else if (megabytes >= 1024) {
		return QString::number(megabytes / 1024) + u" GB"_q;
	}
	return QString::number(megabytes) + u" MB"_q;
}

[[nodiscard]] QString SoundName(Lumigram::Sith::SoundMode mode) {
	using Mode = Lumigram::Sith::SoundMode;
	switch (mode) {
	case Mode::Always: return tr::lng_sith_sound_always(tr::now);
	case Mode::Ghost: return tr::lng_sith_sound_ghost(tr::now);
	default: return tr::lng_sith_sound_never(tr::now);
	}
}

[[nodiscard]] QString AttachmentsFolder() {
	const auto custom = Lumigram::Sith::Settings().attachmentsFolder;
	if (!custom.isEmpty()) {
		return custom;
	}
	return cWorkingDir() + u"lumigram_attachments"_q;
}

void AddToggle(
		SectionBuilder &builder,
		QString id,
		rpl::producer<QString> title,
		bool checked,
		Fn<void(bool)> callback,
		QStringList keywords = {}) {
	const auto button = builder.addButton({
		.id = std::move(id),
		.title = std::move(title),
		.st = &st::settingsButtonNoIcon,
		.toggled = rpl::single(checked),
		.keywords = std::move(keywords),
	});
	if (button) {
		button->toggledValue(
		) | rpl::on_next(
			[handler = std::move(callback)](bool checked) {
				handler(checked);
			},
			button->lifetime());
	}
}

void AddValueButton(
		SectionBuilder &builder,
		QString id,
		rpl::producer<QString> title,
		const QString &label,
		Fn<void()> callback,
		QStringList keywords = {}) {
	builder.addButton({
		.id = std::move(id),
		.title = std::move(title),
		.st = &st::settingsButtonNoIcon,
		.label = rpl::single(label),
		.onClick = std::move(callback),
		.keywords = std::move(keywords),
	});
}

void CycleTrashColor(not_null<Window::SessionController*> controller) {
	auto &settings = Lumigram::Sith::Settings();
	const auto next = (TrashColorIndex(settings.deletedIconColor) + 1)
		% int(kTrashColors.size());
	settings.deletedIconColor = kTrashColors[next];
	Lumigram::Sith::Save();
	controller->showToast(ColorName(settings.deletedIconColor));
}

void CycleInt(
		int &value,
		const std::array<int, 6> &values) {
	auto position = 0;
	for (auto i = 0; i != int(values.size()); ++i) {
		if (values[i] == value) {
			position = i;
			break;
		}
	}
	value = values[(position + 1) % int(values.size())];
	Lumigram::Sith::Save();
}

void CycleSound() {
	using Mode = Lumigram::Sith::SoundMode;
	auto &settings = Lumigram::Sith::Settings();
	switch (settings.ghostSendWithoutSound) {
	case Mode::Never: settings.ghostSendWithoutSound = Mode::Ghost; break;
	case Mode::Ghost: settings.ghostSendWithoutSound = Mode::Always; break;
	default: settings.ghostSendWithoutSound = Mode::Never; break;
	}
	Lumigram::Sith::Save();
}

void BuildSithContent(SectionBuilder &builder) {
	const auto controller = builder.controller();
	const auto settings = Lumigram::Sith::Settings();
	const auto onController = [=](Fn<void()> action) {
		return [=] {
			if (controller) {
				action();
			}
		};
	};

	builder.addSkip(st::settingsCheckboxesSkip);

	AddToggle(
		builder,
		u"lumigram/sith"_q,
		tr::lng_settings_sith(),
		settings.enabled,
		[](bool checked) {
			auto &s = Lumigram::Sith::Settings();
			s.enabled = checked;
			Lumigram::Sith::Save();
		},
		{ u"sith"_q, u"dark"_q, u"ghost"_q, u"deleted"_q });

	builder.addDividerText(tr::lng_sith_master_info());
	builder.addSkip(st::settingsCheckboxesSkip);

	builder.addSubsectionTitle({
		.id = u"lumigram/sith/ghost"_q,
		.title = tr::lng_sith_ghost_section(),
		.keywords = { u"ghost"_q, u"invisible"_q, u"typing"_q },
	});
	builder.addDividerText(tr::lng_sith_ghost_info());

	AddToggle(
		builder,
		u"lumigram/sith/ghost_mode"_q,
		tr::lng_sith_ghost_mode(),
		settings.ghostMode,
		[](bool checked) {
			Lumigram::Sith::SetGhostMode(checked);
		},
		{ u"ghost"_q, u"mode"_q, u"invisible"_q });

	AddToggle(
		builder,
		u"lumigram/sith/ghost_read"_q,
		tr::lng_sith_ghost_dont_send_read(),
		settings.ghostDontSendRead,
		[](bool checked) {
			Lumigram::Sith::Settings().ghostDontSendRead = checked;
			Lumigram::Sith::Save();
		});
	AddToggle(
		builder,
		u"lumigram/sith/ghost_online"_q,
		tr::lng_sith_ghost_dont_send_online(),
		settings.ghostDontSendOnline,
		[](bool checked) {
			Lumigram::Sith::Settings().ghostDontSendOnline = checked;
			Lumigram::Sith::Save();
		});
	AddToggle(
		builder,
		u"lumigram/sith/ghost_typing"_q,
		tr::lng_sith_ghost_dont_send_typing(),
		settings.ghostDontSendTyping,
		[](bool checked) {
			Lumigram::Sith::Settings().ghostDontSendTyping = checked;
			Lumigram::Sith::Save();
		});
	AddToggle(
		builder,
		u"lumigram/sith/ghost_stories"_q,
		tr::lng_sith_ghost_dont_read_stories(),
		settings.ghostDontReadStories,
		[](bool checked) {
			Lumigram::Sith::Settings().ghostDontReadStories = checked;
			Lumigram::Sith::Save();
		});
	AddToggle(
		builder,
		u"lumigram/sith/ghost_offline"_q,
		tr::lng_sith_ghost_offline_after_online(),
		settings.ghostOfflineAfterOnline,
		[](bool checked) {
			Lumigram::Sith::Settings().ghostOfflineAfterOnline = checked;
			Lumigram::Sith::Save();
		});
	AddToggle(
		builder,
		u"lumigram/sith/ghost_read_on_interact"_q,
		tr::lng_sith_ghost_read_on_interact(),
		settings.ghostReadOnInteract,
		[](bool checked) {
			Lumigram::Sith::Settings().ghostReadOnInteract = checked;
			Lumigram::Sith::Save();
		});
	builder.addDividerText(tr::lng_sith_ghost_read_on_interact_info());

	AddToggle(
		builder,
		u"lumigram/sith/ghost_scheduled"_q,
		tr::lng_sith_ghost_schedule_messages(),
		settings.ghostScheduleMessages,
		[](bool checked) {
			Lumigram::Sith::Settings().ghostScheduleMessages = checked;
			Lumigram::Sith::Save();
		});
	builder.addDividerText(tr::lng_sith_ghost_schedule_messages_info());

	AddValueButton(
		builder,
		u"lumigram/sith/ghost_sound"_q,
		tr::lng_sith_ghost_send_without_sound(),
		SoundName(settings.ghostSendWithoutSound),
		onController([=] {
			CycleSound();
			controller->showToast(SoundName(
				Lumigram::Sith::Settings().ghostSendWithoutSound));
		}));
	builder.addDividerText(tr::lng_sith_ghost_send_without_sound_info());

	AddToggle(
		builder,
		u"lumigram/sith/ghost_story_alert"_q,
		tr::lng_sith_ghost_story_alert(),
		settings.ghostStoryAlert,
		[](bool checked) {
			Lumigram::Sith::Settings().ghostStoryAlert = checked;
			Lumigram::Sith::Save();
		});
	builder.addDividerText(tr::lng_sith_ghost_story_alert_info());

	builder.addSkip(st::settingsCheckboxesSkip);
	builder.addSubsectionTitle({
		.id = u"lumigram/sith/spy"_q,
		.title = tr::lng_sith_spy_section(),
		.keywords = { u"spy"_q, u"archive"_q, u"deleted"_q },
	});

	AddToggle(
		builder,
		u"lumigram/sith/spy_mode"_q,
		tr::lng_sith_spy_mode(),
		settings.spyMode,
		[](bool checked) {
			Lumigram::Sith::SetSpyMode(checked);
		},
		{ u"spy"_q, u"mode"_q, u"archive"_q });

	AddToggle(
		builder,
		u"lumigram/sith/save_deleted"_q,
		tr::lng_sith_save_deleted(),
		settings.saveDeleted,
		[](bool checked) {
			Lumigram::Sith::Settings().saveDeleted = checked;
			Lumigram::Sith::Save();
		});
	AddToggle(
		builder,
		u"lumigram/sith/show_deleted"_q,
		tr::lng_sith_show_deleted(),
		settings.showDeleted,
		[](bool checked) {
			Lumigram::Sith::Settings().showDeleted = checked;
			Lumigram::Sith::Save();
		});
	builder.addDividerText(tr::lng_sith_show_deleted_info());

	AddToggle(
		builder,
		u"lumigram/sith/save_edits"_q,
		tr::lng_sith_save_edits(),
		settings.saveEdits,
		[](bool checked) {
			Lumigram::Sith::Settings().saveEdits = checked;
			Lumigram::Sith::Save();
		});
	AddToggle(
		builder,
		u"lumigram/sith/save_bots"_q,
		tr::lng_sith_save_for_bots(),
		settings.saveForBots,
		[](bool checked) {
			Lumigram::Sith::Settings().saveForBots = checked;
			Lumigram::Sith::Save();
		});
	AddToggle(
		builder,
		u"lumigram/sith/save_read_date"_q,
		tr::lng_sith_save_read_date(),
		settings.saveReadDate,
		[](bool checked) {
			Lumigram::Sith::Settings().saveReadDate = checked;
			Lumigram::Sith::Save();
		});
	AddToggle(
		builder,
		u"lumigram/sith/save_last_seen"_q,
		tr::lng_sith_save_last_seen(),
		settings.saveLastSeen,
		[](bool checked) {
			Lumigram::Sith::Settings().saveLastSeen = checked;
			Lumigram::Sith::Save();
		});
	AddToggle(
		builder,
		u"lumigram/sith/save_attachments"_q,
		tr::lng_sith_save_attachments(),
		settings.saveAttachments,
		[](bool checked) {
			Lumigram::Sith::Settings().saveAttachments = checked;
			Lumigram::Sith::Save();
		});

	AddValueButton(
		builder,
		u"lumigram/sith/attachments_folder"_q,
		tr::lng_sith_attachments_folder(),
		QFileInfo(AttachmentsFolder()).fileName(),
		onController([=] {
			controller->show(
				Ui::MakeInformBox({ .text = AttachmentsFolder() }));
		}));

	AddValueButton(
		builder,
		u"lumigram/sith/max_folder_size"_q,
		tr::lng_sith_max_folder_size(),
		SizeName(settings.maxFolderSize),
		onController([=] {
			CycleInt(Lumigram::Sith::Settings().maxFolderSize, kFolderSizes);
			controller->showToast(SizeName(
				Lumigram::Sith::Settings().maxFolderSize));
		}));

	AddValueButton(
		builder,
		u"lumigram/sith/max_deleted_size"_q,
		tr::lng_sith_max_deleted_size(),
		SizeName(settings.maxDeletedSize),
		onController([=] {
			CycleInt(Lumigram::Sith::Settings().maxDeletedSize, kArchiveSizes);
			controller->showToast(SizeName(
				Lumigram::Sith::Settings().maxDeletedSize));
		}));

	AddValueButton(
		builder,
		u"lumigram/sith/trash_color"_q,
		tr::lng_sith_trash_color(),
		ColorName(settings.deletedIconColor),
		onController([=] {
			CycleTrashColor(controller);
		}));

	builder.addDivider();
	builder.addSkip(st::settingsCheckboxesSkip);

	AddValueButton(
		builder,
		u"lumigram/sith/archive_count"_q,
		tr::lng_sith_archive_count(),
		QString::number(Lumigram::Sith::ArchiveCount()),
		onController([=] {
			controller->show(Ui::MakeInformBox({
				.text = QString::number(Lumigram::Sith::ArchiveCount()),
			}));
		}));

	AddValueButton(
		builder,
		u"lumigram/sith/export"_q,
		tr::lng_sith_export(),
		QString(),
		onController([=] {
			const auto done = Lumigram::Sith::ExportArchive(
				Lumigram::Sith::ExportPath());
			controller->showToast(done
				? tr::lng_sith_export_done(tr::now)
				: tr::lng_sith_import_failed(tr::now));
		}),
		{ u"export"_q, u"archive"_q });

	AddValueButton(
		builder,
		u"lumigram/sith/import"_q,
		tr::lng_sith_import(),
		QString(),
		onController([=] {
			const auto done = Lumigram::Sith::ImportArchive(
				Lumigram::Sith::ExportPath());
			controller->showToast(done
				? tr::lng_sith_import_done(tr::now)
				: tr::lng_sith_import_failed(tr::now));
		}),
		{ u"import"_q, u"archive"_q });

	AddValueButton(
		builder,
		u"lumigram/sith/clear"_q,
		tr::lng_sith_clear(),
		QString(),
		onController([=] {
			controller->show(Ui::MakeConfirmBox({
				.text = tr::lng_sith_clear_confirm(),
				.confirmed = [=] {
					Lumigram::Sith::ClearArchive();
					controller->showToast(tr::lng_sith_cleared(tr::now));
				},
				.confirmText = tr::lng_sith_clear(),
				.cancelText = tr::lng_cancel(),
			}));
		}),
		{ u"clear"_q, u"archive"_q });

	builder.addDividerText(tr::lng_sith_spy_info());
}

class Sith : public Section<Sith> {
public:
	Sith(
		QWidget *parent,
		not_null<Window::SessionController*> controller);

	[[nodiscard]] rpl::producer<QString> title() override;

private:
	void setupContent();

};

const auto kMeta = BuildHelper({
	.id = Sith::Id(),
	.parentId = MainId(),
	.title = &tr::lng_settings_sith,
	.icon = &st::menuIconStealth,
}, [](SectionBuilder &builder) {
	BuildSithContent(builder);
});

const SectionBuildMethod kSithSection = kMeta.build;

Sith::Sith(
	QWidget *parent,
	not_null<Window::SessionController*> controller)
: Section(parent, controller) {
	setupContent();
}

rpl::producer<QString> Sith::title() {
	return tr::lng_settings_sith();
}

void Sith::setupContent() {
	const auto content = Ui::CreateChild<Ui::VerticalLayout>(this);
	build(content, kSithSection);
	Ui::ResizeFitChild(this, content);
}

} // namespace

Type SithId() {
	return Sith::Id();
}

} // namespace Settings
