/*
Scene Explorer
Copyright (C) 2026 hjmeneses

This program is free software; you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation; either version 2 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License along
with this program. If not, see <https://www.gnu.org/licenses/>
*/

#include "explorer-dock.hpp"

#include <obs-module.h>
#include <obs.hpp>

#include <QAction>
#include <QHeaderView>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QPushButton>
#include <QScrollBar>
#include <QTreeWidget>
#include <QTreeWidgetItemIterator>
#include <QVBoxLayout>

#include <algorithm>

namespace {

enum Role {
	RoleKey = Qt::UserRole,
	RoleKind,
	RoleName,
	RoleOwner,
	RoleHome,
	RoleItemId,
	RoleFold,
	RoleTruncated,
};

enum Column { ColName = 0, ColBadge = 1 };

constexpr int kMaxDepth = 8;
constexpr int kPollMs = 700;

QString tr_(const char *key)
{
	return QString::fromUtf8(obs_module_text(key));
}

QString qstr(const std::string &s)
{
	return QString::fromStdString(s);
}

// Case-insensitive and accent-insensitive: "cancion" finds "Canción"
QString fold(const QString &s)
{
	const QString d = s.normalized(QString::NormalizationForm_D);
	QString out;
	out.reserve(d.size());
	for (const QChar c : d) {
		if (c.category() != QChar::Mark_NonSpacing)
			out.append(c);
	}
	return out.toCaseFolded();
}

std::vector<OBSSceneItem> itemsOf(obs_scene_t *scene)
{
	std::vector<OBSSceneItem> items;
	if (!scene)
		return items;
	obs_scene_enum_items(
		scene,
		[](obs_scene_t *, obs_sceneitem_t *item, void *param) {
			static_cast<std::vector<OBSSceneItem> *>(param)->emplace_back(item);
			return true;
		},
		&items);
	// OBS lists bottom to top; the Sources list shows the top item first
	std::reverse(items.begin(), items.end());
	return items;
}

// The source's filters, in the order of its Filters window, as the first children of its node
void addFilters(obs_source_t *source, const std::string &home, std::vector<ExplorerNode> &out)
{
	struct Ctx {
		std::string owner;
		const std::string &home;
		std::vector<ExplorerNode> &out;
	} ctx{obs_source_get_name(source) ? obs_source_get_name(source) : "", home, out};
	obs_source_enum_filters(
		source,
		[](obs_source_t *, obs_source_t *filter, void *param) {
			auto *c = static_cast<Ctx *>(param);
			ExplorerNode node;
			node.kind = ExplorerNode::Kind::Filter;
			node.name = obs_source_get_name(filter) ? obs_source_get_name(filter) : "";
			node.typeId = obs_source_get_id(filter) ? obs_source_get_id(filter) : "";
			node.owner = c->owner;
			node.home = c->home;
			node.visible = obs_source_enabled(filter);
			c->out.push_back(std::move(node));
		},
		&ctx);
}

void addItems(obs_scene_t *scene, const std::string &owner, const std::string &home, int depth,
	      std::vector<obs_source_t *> &path, std::vector<ExplorerNode> &out)
{
	for (const OBSSceneItem &item : itemsOf(scene)) {
		obs_source_t *source = obs_sceneitem_get_source(item);
		if (!source)
			continue;

		ExplorerNode node;
		node.name = obs_source_get_name(source) ? obs_source_get_name(source) : "";
		node.typeId = obs_source_get_id(source) ? obs_source_get_id(source) : "";
		node.owner = owner;
		node.home = home;
		node.itemId = obs_sceneitem_get_id(item);
		node.visible = obs_sceneitem_visible(item);
		addFilters(source, home, node.children);

		if (obs_sceneitem_is_group(item)) {
			node.kind = ExplorerNode::Kind::Group;
			// Items inside a group are selected from the scene that holds the group
			addItems(obs_sceneitem_group_get_scene(item), node.name, home, depth + 1, path, node.children);
		} else if (obs_scene_t *nested = obs_scene_from_source(source)) {
			node.kind = ExplorerNode::Kind::NestedScene;
			const bool loop = std::find(path.begin(), path.end(), source) != path.end();
			if (loop || depth >= kMaxDepth) {
				node.truncated = true;
			} else {
				path.push_back(source);
				addItems(nested, node.name, node.name, depth + 1, path, node.children);
				path.pop_back();
			}
		}
		out.push_back(std::move(node));
	}
}

std::vector<ExplorerNode> takeSnapshot()
{
	std::vector<ExplorerNode> scenes;
	obs_frontend_source_list list = {};
	obs_frontend_get_scenes(&list);
	for (size_t i = 0; i < list.sources.num; i++) {
		obs_source_t *source = list.sources.array[i];
		ExplorerNode node;
		node.kind = ExplorerNode::Kind::Scene;
		node.name = obs_source_get_name(source) ? obs_source_get_name(source) : "";
		node.typeId = "scene";
		std::vector<obs_source_t *> path{source};
		addFilters(source, node.name, node.children);
		addItems(obs_scene_from_source(source), node.name, node.name, 0, path, node.children);
		scenes.push_back(std::move(node));
	}
	obs_frontend_source_list_free(&list);
	return scenes;
}

std::string currentSceneName(bool preview)
{
	OBSSourceAutoRelease source = preview ? obs_frontend_get_current_preview_scene()
					      : obs_frontend_get_current_scene();
	const char *name = source ? obs_source_get_name(source) : nullptr;
	return name ? name : "";
}

void switchToScene(const QString &name)
{
	OBSSourceAutoRelease scene = obs_get_source_by_name(name.toUtf8().constData());
	if (!scene || !obs_scene_from_source(scene))
		return;
	if (obs_frontend_preview_program_mode_active())
		obs_frontend_set_current_preview_scene(scene);
	else
		obs_frontend_set_current_scene(scene);
}

void deselectAll(obs_scene_t *scene)
{
	for (const OBSSceneItem &item : itemsOf(scene)) {
		obs_sceneitem_select(item, false);
		if (obs_sceneitem_is_group(item))
			deselectAll(obs_sceneitem_group_get_scene(item));
	}
}

// Finds the item again by its owner's name and id; nullptr if it was removed in the meantime.
// The returned item is not referenced: use it right away, on the UI thread.
obs_sceneitem_t *findItem(const QString &owner, int64_t id)
{
	OBSSourceAutoRelease source = obs_get_source_by_name(owner.toUtf8().constData());
	obs_scene_t *scene = source ? obs_group_or_scene_from_source(source) : nullptr;
	return scene ? obs_scene_find_sceneitem_by_id(scene, id) : nullptr;
}

void selectItem(const QString &home, const QString &owner, int64_t id)
{
	OBSSourceAutoRelease homeSource = obs_get_source_by_name(home.toUtf8().constData());
	obs_scene_t *homeScene = homeSource ? obs_scene_from_source(homeSource) : nullptr;
	obs_sceneitem_t *item = findItem(owner, id);
	if (!homeScene || !item)
		return;
	deselectAll(homeScene);
	obs_sceneitem_select(item, true);
}

void openFilters(const QString &sourceName)
{
	OBSSourceAutoRelease source = obs_get_source_by_name(sourceName.toUtf8().constData());
	if (source)
		obs_frontend_open_source_filters(source);
}

// Finds the filter again by its source's name and its own; not referenced past the call
OBSSourceAutoRelease findFilter(const QString &sourceName, const QString &filterName)
{
	OBSSourceAutoRelease source = obs_get_source_by_name(sourceName.toUtf8().constData());
	return source ? obs_source_get_filter_by_name(source, filterName.toUtf8().constData()) : nullptr;
}

} // namespace

ExplorerDock::ExplorerDock(QWidget *parent) : QWidget(parent)
{
	auto *layout = new QVBoxLayout(this);
	layout->setContentsMargins(4, 4, 4, 4);
	layout->setSpacing(4);

	search = new QLineEdit(this);
	search->setPlaceholderText(tr_("Search"));
	search->setClearButtonEnabled(true);
	search->installEventFilter(this);
	layout->addWidget(search);

	tree = new QTreeWidget(this);
	tree->setColumnCount(2);
	tree->setHeaderHidden(true);
	tree->header()->setStretchLastSection(false);
	tree->header()->setSectionResizeMode(ColName, QHeaderView::Stretch);
	tree->header()->setSectionResizeMode(ColBadge, QHeaderView::ResizeToContents);
	tree->setUniformRowHeights(true);
	tree->setExpandsOnDoubleClick(false);
	tree->setContextMenuPolicy(Qt::CustomContextMenu);
	tree->setIconSize(QSize(16, 16));
	tree->installEventFilter(this);
	layout->addWidget(tree, 1);

	status = new QLabel(this);
	status->setVisible(false);
	layout->addWidget(status);

	connect(search, &QLineEdit::textChanged, this, [this] { applyFilter(); });
	connect(tree, &QTreeWidget::itemActivated, this, [this](QTreeWidgetItem *item) { activate(item); });
	connect(tree, &QTreeWidget::customContextMenuRequested, this, &ExplorerDock::showMenu);
	connect(tree, &QTreeWidget::itemExpanded, this, [this](QTreeWidgetItem *item) {
		if (!applying && search->text().isEmpty())
			expanded.insert(item->data(ColName, RoleKey).toString());
	});
	connect(tree, &QTreeWidget::itemCollapsed, this, [this](QTreeWidgetItem *item) {
		if (!applying && search->text().isEmpty())
			expanded.remove(item->data(ColName, RoleKey).toString());
	});

	// OBS has no signal for "something changed in any scene", so while the dock is visible it
	// compares a cheap copy of the structure a few times per second
	pollTimer.setInterval(kPollMs);
	connect(&pollTimer, &QTimer::timeout, this, [this] { refresh(); });
	refreshTimer.setSingleShot(true);
	refreshTimer.setInterval(50);
	connect(&refreshTimer, &QTimer::timeout, this, [this] { refresh(true); });

	obs_frontend_add_event_callback(frontendEvent, this);
}

ExplorerDock::~ExplorerDock()
{
	obs_frontend_remove_event_callback(frontendEvent, this);
}

void ExplorerDock::frontendEvent(enum obs_frontend_event event, void *data)
{
	auto *d = static_cast<ExplorerDock *>(data);
	switch (event) {
	case OBS_FRONTEND_EVENT_FINISHED_LOADING:
	case OBS_FRONTEND_EVENT_SCENE_COLLECTION_CHANGED:
		d->exiting = false;
		d->expanded.clear();
		d->built = false;
		d->refreshTimer.start();
		break;
	case OBS_FRONTEND_EVENT_SCENE_LIST_CHANGED:
	case OBS_FRONTEND_EVENT_SCENE_CHANGED:
	case OBS_FRONTEND_EVENT_PREVIEW_SCENE_CHANGED:
	case OBS_FRONTEND_EVENT_STUDIO_MODE_ENABLED:
	case OBS_FRONTEND_EVENT_STUDIO_MODE_DISABLED:
		d->refreshTimer.start();
		break;
	case OBS_FRONTEND_EVENT_THEME_CHANGED:
		d->icons.clear();
		d->refresh(true);
		break;
	case OBS_FRONTEND_EVENT_SCENE_COLLECTION_CLEANUP:
	case OBS_FRONTEND_EVENT_EXIT:
		// Do not look at the collection while OBS tears it down
		d->exiting = true;
		d->pollTimer.stop();
		d->refreshTimer.stop();
		d->snapshot.clear();
		d->tree->clear();
		break;
	default:
		break;
	}
}

void ExplorerDock::showEvent(QShowEvent *event)
{
	QWidget::showEvent(event);
	if (!exiting) {
		pollTimer.start();
		refresh();
	}
}

void ExplorerDock::hideEvent(QHideEvent *event)
{
	QWidget::hideEvent(event);
	pollTimer.stop();
}

bool ExplorerDock::eventFilter(QObject *watched, QEvent *event)
{
	if (event->type() != QEvent::KeyPress)
		return QWidget::eventFilter(watched, event);

	auto *key = static_cast<QKeyEvent *>(event);
	if (watched == search) {
		if (key->key() == Qt::Key_Down) {
			tree->setFocus();
			if (!tree->currentItem() || tree->currentItem()->isHidden())
				tree->setCurrentItem(tree->topLevelItemCount() ? tree->topLevelItem(0) : nullptr);
			return true;
		}
		if (key->key() == Qt::Key_Return || key->key() == Qt::Key_Enter) {
			// Go to the first match
			for (QTreeWidgetItemIterator it(tree); *it; ++it) {
				if (!(*it)->isHidden() && (*it)->font(ColName).bold()) {
					tree->setCurrentItem(*it);
					activate(*it);
					break;
				}
			}
			return true;
		}
		if (key->key() == Qt::Key_Escape && !search->text().isEmpty()) {
			search->clear();
			return true;
		}
	} else if (watched == tree && !key->text().isEmpty() && key->text().at(0).isPrint() &&
		   !(key->modifiers() & (Qt::ControlModifier | Qt::AltModifier))) {
		// Typing on the tree goes to the search box
		search->setFocus();
		search->insert(key->text());
		return true;
	}
	return QWidget::eventFilter(watched, event);
}

void ExplorerDock::refresh(bool force)
{
	if (exiting || !isVisible())
		return;

	std::vector<ExplorerNode> next = takeSnapshot();
	std::string program = currentSceneName(false);
	std::string preview = obs_frontend_preview_program_mode_active() ? currentSceneName(true) : std::string();
	if (built && !force && next == snapshot && program == programScene && preview == previewScene)
		return;

	snapshot = std::move(next);
	programScene = std::move(program);
	previewScene = std::move(preview);
	rebuild();
}

void ExplorerDock::rebuild()
{
	if (!built) {
		// First time for this collection: open the scene that is being worked on
		const std::string &open = previewScene.empty() ? programScene : previewScene;
		if (!open.empty())
			expanded.insert(qstr(open));
	}

	const QString currentKey = tree->currentItem() ? tree->currentItem()->data(ColName, RoleKey).toString()
						       : QString();
	const int scroll = tree->verticalScrollBar() ? tree->verticalScrollBar()->value() : 0;

	applying = true;
	tree->setUpdatesEnabled(false);
	tree->clear();
	for (const ExplorerNode &scene : snapshot)
		addNode(nullptr, scene, QString(), QString());
	built = true;
	applying = false;

	applyFilter();

	if (!currentKey.isEmpty()) {
		for (QTreeWidgetItemIterator it(tree); *it; ++it) {
			if ((*it)->data(ColName, RoleKey).toString() == currentKey) {
				tree->setCurrentItem(*it);
				break;
			}
		}
	}
	if (tree->verticalScrollBar())
		tree->verticalScrollBar()->setValue(scroll);
	tree->setUpdatesEnabled(true);
}

QTreeWidgetItem *ExplorerDock::addNode(QTreeWidgetItem *parent, const ExplorerNode &node, const QString &parentKey,
				       const QString &parentPath)
{
	const QString name = qstr(node.name);
	// A filter's key is marked apart: a filter and a source may share a name under the same parent
	const QString segment = node.kind == ExplorerNode::Kind::Filter ? QChar(0x1e) + name : name;
	const QString key = parentKey.isEmpty() ? segment : parentKey + QChar(0x1f) + segment;
	const QString path = parentPath.isEmpty() ? name : parentPath + QStringLiteral(" › ") + name;

	auto *item = parent ? new QTreeWidgetItem(parent) : new QTreeWidgetItem(tree);
	item->setText(ColName, name);
	item->setIcon(ColName, iconFor(node));
	item->setData(ColName, RoleKey, key);
	item->setData(ColName, RoleKind, static_cast<int>(node.kind));
	item->setData(ColName, RoleName, name);
	item->setData(ColName, RoleOwner, qstr(node.owner));
	item->setData(ColName, RoleHome, qstr(node.home));
	item->setData(ColName, RoleItemId, static_cast<qlonglong>(node.itemId));
	item->setData(ColName, RoleFold, fold(name));
	item->setData(ColName, RoleTruncated, node.truncated);

	QString type;
	if (node.kind == ExplorerNode::Kind::Scene || node.kind == ExplorerNode::Kind::NestedScene)
		type = tr_("Scene");
	else if (node.kind == ExplorerNode::Kind::Group)
		type = tr_("Group");
	else if (const char *display = obs_source_get_display_name(node.typeId.c_str()))
		type = QString::fromUtf8(display);
	item->setToolTip(ColName, type.isEmpty() ? path : path + QStringLiteral("\n") + type);

	QString badge;
	if (node.kind == ExplorerNode::Kind::Scene) {
		if (node.name == programScene)
			badge = tr_("Live");
		else if (node.name == previewScene)
			badge = tr_("Preview");
	} else if (!node.visible) {
		badge = tr_(node.kind == ExplorerNode::Kind::Filter ? "Disabled" : "Hidden");
	}
	if (!badge.isEmpty()) {
		item->setText(ColBadge, badge);
		QColor color = palette().color(QPalette::PlaceholderText);
		if (node.kind == ExplorerNode::Kind::Scene && node.name == programScene)
			color = QColor(0xe0, 0x4b, 0x4b);
		item->setForeground(ColBadge, color);
		QFont small = item->font(ColBadge);
		small.setPointSizeF(small.pointSizeF() * 0.85);
		item->setFont(ColBadge, small);
	}
	if (!node.visible)
		item->setForeground(ColName, palette().color(QPalette::PlaceholderText));

	for (const ExplorerNode &child : node.children)
		addNode(item, child, key, path);
	return item;
}

void ExplorerDock::applyFilter()
{
	const QString query = fold(search->text().trimmed());
	int matches = 0;

	applying = true;
	for (int i = 0; i < tree->topLevelItemCount(); i++)
		filterItem(tree->topLevelItem(i), query, matches);
	if (query.isEmpty()) {
		for (int i = 0; i < tree->topLevelItemCount(); i++)
			restoreExpansion(tree->topLevelItem(i));
	}
	applying = false;

	if (query.isEmpty()) {
		status->setVisible(false);
	} else {
		status->setText(matches ? tr_("Results").arg(matches) : tr_("NoResults"));
		status->setVisible(true);
	}
}

bool ExplorerDock::filterItem(QTreeWidgetItem *item, const QString &query, int &matches)
{
	const bool self = !query.isEmpty() && item->data(ColName, RoleFold).toString().contains(query);
	bool child = false;
	for (int i = 0; i < item->childCount(); i++) {
		if (filterItem(item->child(i), query, matches))
			child = true;
	}

	QFont font = item->font(ColName);
	font.setBold(self);
	item->setFont(ColName, font);

	if (query.isEmpty()) {
		item->setHidden(false);
		return false;
	}
	if (self)
		matches++;
	item->setHidden(!self && !child);
	item->setExpanded(child);
	return self || child;
}

void ExplorerDock::restoreExpansion(QTreeWidgetItem *item)
{
	item->setExpanded(expanded.contains(item->data(ColName, RoleKey).toString()));
	for (int i = 0; i < item->childCount(); i++)
		restoreExpansion(item->child(i));
}

void ExplorerDock::setAllExpanded(bool expand)
{
	if (expand)
		tree->expandAll();
	else
		tree->collapseAll();
}

void ExplorerDock::activate(QTreeWidgetItem *item)
{
	if (!item)
		return;
	goTo(static_cast<ExplorerNode::Kind>(item->data(ColName, RoleKind).toInt()),
	     item->data(ColName, RoleName).toString(), item->data(ColName, RoleHome).toString(),
	     item->data(ColName, RoleOwner).toString(), item->data(ColName, RoleItemId).toLongLong());
}

void ExplorerDock::goTo(ExplorerNode::Kind kind, const QString &name, const QString &home, const QString &owner,
			int64_t id)
{
	if (kind == ExplorerNode::Kind::Scene) {
		switchToScene(name);
		return;
	}
	if (kind == ExplorerNode::Kind::Filter) {
		openFilters(owner);
		return;
	}
	switchToScene(home);
	// Let the Sources list load the scene before selecting in it
	QTimer::singleShot(0, this, [home, owner, id] { selectItem(home, owner, id); });
}

void ExplorerDock::showMenu(const QPoint &pos)
{
	QTreeWidgetItem *item = tree->itemAt(pos);
	QMenu menu(this);

	if (item) {
		const auto kind = static_cast<ExplorerNode::Kind>(item->data(ColName, RoleKind).toInt());
		const QString name = item->data(ColName, RoleName).toString();
		const QString owner = item->data(ColName, RoleOwner).toString();
		const int64_t id = item->data(ColName, RoleItemId).toLongLong();

		if (kind == ExplorerNode::Kind::Filter) {
			menu.addAction(tr_("Filters"), [owner] { openFilters(owner); });
			OBSSourceAutoRelease filter = findFilter(owner, name);
			const bool enabled = filter && obs_source_enabled(filter);
			QAction *toggle =
				menu.addAction(tr_(enabled ? "Disable" : "Enable"), [this, owner, name, enabled] {
					if (OBSSourceAutoRelease target = findFilter(owner, name))
						obs_source_set_enabled(target, !enabled);
					refresh(true);
				});
			toggle->setEnabled(filter != nullptr);
			menu.addSeparator();
			menu.addAction(tr_("ExpandAll"), [this] { setAllExpanded(true); });
			menu.addAction(tr_("CollapseAll"), [this] { setAllExpanded(false); });
			menu.exec(tree->viewport()->mapToGlobal(pos));
			return;
		}

		menu.addAction(tr_(kind == ExplorerNode::Kind::Scene ? "GoToScene" : "SelectInScene"),
			       [this, kind, name, owner, id, home = item->data(ColName, RoleHome).toString()] {
				       goTo(kind, name, home, owner, id);
			       });
		if (kind == ExplorerNode::Kind::NestedScene)
			menu.addAction(tr_("OpenScene"), [name] { switchToScene(name); });

		if (kind != ExplorerNode::Kind::Scene) {
			obs_sceneitem_t *sceneItem = findItem(owner, id);
			const bool visible = sceneItem && obs_sceneitem_visible(sceneItem);
			QAction *toggle = menu.addAction(tr_(visible ? "Hide" : "Show"), [this, owner, id, visible] {
				if (obs_sceneitem_t *target = findItem(owner, id))
					obs_sceneitem_set_visible(target, !visible);
				refresh(true);
			});
			toggle->setEnabled(sceneItem != nullptr);
		}

		menu.addSeparator();
		if (kind == ExplorerNode::Kind::Item) {
			menu.addAction(tr_("Properties"), [name] {
				OBSSourceAutoRelease source = obs_get_source_by_name(name.toUtf8().constData());
				if (source)
					obs_frontend_open_source_properties(source);
			});
		}
		menu.addAction(tr_("Filters"), [name] {
			OBSSourceAutoRelease source = obs_get_source_by_name(name.toUtf8().constData());
			if (source)
				obs_frontend_open_source_filters(source);
		});
		menu.addSeparator();
	}

	menu.addAction(tr_("ExpandAll"), [this] { setAllExpanded(true); });
	menu.addAction(tr_("CollapseAll"), [this] { setAllExpanded(false); });
	menu.exec(tree->viewport()->mapToGlobal(pos));
}

QIcon ExplorerDock::iconFor(const ExplorerNode &node)
{
	QString cacheKey;
	const char *property = nullptr;
	switch (node.kind) {
	case ExplorerNode::Kind::Scene:
	case ExplorerNode::Kind::NestedScene:
		cacheKey = QStringLiteral("#scene");
		property = "sceneIcon";
		break;
	case ExplorerNode::Kind::Group:
		cacheKey = QStringLiteral("#group");
		property = "groupIcon";
		break;
	case ExplorerNode::Kind::Item:
		cacheKey = qstr(node.typeId);
		break;
	case ExplorerNode::Kind::Filter:
		cacheKey = QStringLiteral("#filter");
		break;
	}

	auto cached = icons.constFind(cacheKey);
	if (cached != icons.constEnd())
		return *cached;

	// The icons belong to the OBS theme: they are properties of the main window, set from its QSS
	QObject *main = static_cast<QObject *>(obs_frontend_get_main_window());
	auto themeIcon = [main](const char *name) {
		return main ? main->property(name).value<QIcon>() : QIcon();
	};

	QIcon icon;
	if (node.kind == ExplorerNode::Kind::Filter) {
		// The filter icon is not a main window property: the theme gives it to buttons of class
		// "icon-filter" (themeID "filtersIcon" in older themes), so a hidden button asks for it
		if (auto *mainWidget = static_cast<QWidget *>(obs_frontend_get_main_window())) {
			QPushButton probe(mainWidget);
			probe.setVisible(false);
			probe.setProperty("class", QStringLiteral("icon-filter"));
			probe.setProperty("themeID", QStringLiteral("filtersIcon"));
			probe.ensurePolished();
			icon = probe.icon();
		}
		if (icon.isNull())
			icon = themeIcon("defaultIcon");
	} else if (property) {
		icon = themeIcon(property);
	} else {
		const char *id = node.typeId.c_str();
		switch (obs_source_get_icon_type(id)) {
		case OBS_ICON_TYPE_IMAGE:
			icon = themeIcon("imageIcon");
			break;
		case OBS_ICON_TYPE_COLOR:
			icon = themeIcon("colorIcon");
			break;
		case OBS_ICON_TYPE_SLIDESHOW:
			icon = themeIcon("slideshowIcon");
			break;
		case OBS_ICON_TYPE_AUDIO_INPUT:
			icon = themeIcon("audioInputIcon");
			break;
		case OBS_ICON_TYPE_AUDIO_OUTPUT:
			icon = themeIcon("audioOutputIcon");
			break;
		case OBS_ICON_TYPE_DESKTOP_CAPTURE:
			icon = themeIcon("desktopCapIcon");
			break;
		case OBS_ICON_TYPE_WINDOW_CAPTURE:
			icon = themeIcon("windowCapIcon");
			break;
		case OBS_ICON_TYPE_GAME_CAPTURE:
			icon = themeIcon("gameCapIcon");
			break;
		case OBS_ICON_TYPE_CAMERA:
			icon = themeIcon("cameraIcon");
			break;
		case OBS_ICON_TYPE_TEXT:
			icon = themeIcon("textIcon");
			break;
		case OBS_ICON_TYPE_MEDIA:
			icon = themeIcon("mediaIcon");
			break;
		case OBS_ICON_TYPE_BROWSER:
			icon = themeIcon("browserIcon");
			break;
		case OBS_ICON_TYPE_PROCESS_AUDIO_OUTPUT:
			icon = themeIcon("audioProcessOutputIcon");
			break;
		case OBS_ICON_TYPE_CUSTOM: {
			const char *path = obs_frontend_is_theme_dark() ? obs_source_get_dark_icon(id)
									: obs_source_get_light_icon(id);
			if (path && *path)
				icon = QIcon(QString::fromUtf8(path));
			bfree(const_cast<char *>(path));
			break;
		}
		default:
			break;
		}
		if (icon.isNull())
			icon = themeIcon("defaultIcon");
	}

	icons.insert(cacheKey, icon);
	return icon;
}
