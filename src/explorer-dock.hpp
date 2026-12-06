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

#pragma once

#include <obs-frontend-api.h>

#include <QHash>
#include <QIcon>
#include <QSet>
#include <QTimer>
#include <QWidget>

#include <cstdint>
#include <string>
#include <vector>

class QLabel;
class QLineEdit;
class QTreeWidget;
class QTreeWidgetItem;

// A copy of the scene collection's structure. It holds no OBS pointers: everything is found again
// by name (source names are unique) and scene item id when the user acts on it.
struct ExplorerNode {
	enum class Kind { Scene, Item, Group, NestedScene, Filter };

	Kind kind = Kind::Item;
	std::string name;   // source name (filter name for filters)
	std::string typeId; // source type id, for the icon
	std::string owner; // scene or group that holds this item (empty for top-level scenes); for a filter, its source
	std::string home;  // scene to open so the item can be selected in the Sources list
	int64_t itemId = 0;
	bool visible = true;    // for a filter: enabled
	bool truncated = false; // nested scene not expanded again (it contains itself, or too deep)
	std::vector<ExplorerNode> children;

	bool operator==(const ExplorerNode &o) const
	{
		return kind == o.kind && itemId == o.itemId && visible == o.visible && truncated == o.truncated &&
		       name == o.name && typeId == o.typeId && owner == o.owner && home == o.home &&
		       children == o.children;
	}
	bool operator!=(const ExplorerNode &o) const { return !(*this == o); }
};

class ExplorerDock : public QWidget {
	Q_OBJECT

public:
	explicit ExplorerDock(QWidget *parent = nullptr);
	~ExplorerDock() override;

protected:
	void showEvent(QShowEvent *event) override;
	void hideEvent(QHideEvent *event) override;
	bool eventFilter(QObject *watched, QEvent *event) override;

private:
	static void frontendEvent(enum obs_frontend_event event, void *data);

	void refresh(bool force = false);
	void rebuild();
	QTreeWidgetItem *addNode(QTreeWidgetItem *parent, const ExplorerNode &node, const QString &parentKey,
				 const QString &parentPath);
	void applyFilter();
	bool filterItem(QTreeWidgetItem *item, const QString &query, int &matches);
	void restoreExpansion(QTreeWidgetItem *item);

	void activate(QTreeWidgetItem *item);
	void goTo(ExplorerNode::Kind kind, const QString &name, const QString &home, const QString &owner, int64_t id);
	void showMenu(const QPoint &pos);
	void setAllExpanded(bool expanded);

	QIcon iconFor(const ExplorerNode &node);

	QLineEdit *search = nullptr;
	QLabel *status = nullptr;
	QTreeWidget *tree = nullptr;
	QTimer pollTimer;
	QTimer refreshTimer;

	std::vector<ExplorerNode> snapshot;
	std::string programScene;
	std::string previewScene;
	bool built = false;
	bool applying = false; // expansion changes made by code, not by the user
	bool exiting = false;

	QSet<QString> expanded; // keys of the items the user left open
	QHash<QString, QIcon> icons;
};
