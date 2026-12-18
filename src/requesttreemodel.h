/*

This file is part of apicute.
Copyright 2026, Michał Szczepaniak <m.szczepaniak.000@gmail.com>

apicute is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

apicute is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with apicute. If not, see <http://www.gnu.org/licenses/>.

*/

#ifndef REQUESTTREEMODEL_H
#define REQUESTTREEMODEL_H

#include <QAbstractItemModel>
#include <QUrl>
#include "workspace.h"
#include "request.h"

class RequestTreeModel : public QAbstractItemModel
{
    Q_OBJECT
public:
    enum RequestTreeRoles {
        NameRole = Qt::UserRole + 1,
        IsFolderRole,
        MethodRole,
        NodeRole
    };

    explicit RequestTreeModel(Workspace *workspace, QObject *parent = nullptr);

    QModelIndex index(int row, int column, const QModelIndex &parent = QModelIndex()) const override;
    QModelIndex parent(const QModelIndex &index) const override;
    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    int columnCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    Q_INVOKABLE QModelIndex indexOf(Node *node) const;
    Q_INVOKABLE Node* nodeAt(const QModelIndex &index) const;
    Q_INVOKABLE Request* createRequest(Node *at);
    Q_INVOKABLE Folder* createFolder(Node *at);
    Q_INVOKABLE Node* duplicate(Node *node);
    Q_INVOKABLE void remove(Node *node);
    Q_INVOKABLE bool move(Node *node, Node *target);
    Q_INVOKABLE QVariantList expandedIndexes() const;
    Q_INVOKABLE QString importInsomnia(QUrl url);

private slots:
    void onNodeChanged(Node *node);

private:
    Folder* folderFor(const QModelIndex &index) const;
    Folder* targetFolder(Node *at) const;
    void insert(Folder *folder, int row, Node *node);
    void collectExpanded(Folder *folder, QVariantList &indexes) const;

private:
    Workspace *_workspace;
    bool _changingStructure;
};

#endif // REQUESTTREEMODEL_H
