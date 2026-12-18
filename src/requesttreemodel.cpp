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

#include "requesttreemodel.h"
#include "insomniaimporter.h"

RequestTreeModel::RequestTreeModel(Workspace *workspace, QObject *parent) :
    QAbstractItemModel(parent),
    _workspace(workspace),
    _changingStructure(false)
{
    connect(_workspace, &Workspace::rootAboutToChange, this, [this](){
        beginResetModel();
    });
    connect(_workspace, &Workspace::rootChanged, this, [this](){
        connect(_workspace->getRoot(), &Node::nodeChanged, this, &RequestTreeModel::onNodeChanged);
        endResetModel();
    });
    connect(_workspace->getRoot(), &Node::nodeChanged, this, &RequestTreeModel::onNodeChanged);
}

QModelIndex RequestTreeModel::index(int row, int column, const QModelIndex &parent) const
{
    Folder *folder = folderFor(parent);
    if (folder == nullptr || column != 0 || row < 0 || row >= folder->childCount()) {
        return QModelIndex();
    }

    return createIndex(row, column, folder->childAt(row));
}

QModelIndex RequestTreeModel::parent(const QModelIndex &index) const
{
    if (!index.isValid()) {
        return QModelIndex();
    }

    return indexOf(nodeAt(index)->getParentFolder());
}

int RequestTreeModel::rowCount(const QModelIndex &parent) const
{
    if (parent.column() > 0) {
        return 0;
    }

    Folder *folder = folderFor(parent);

    return folder == nullptr ? 0 : folder->childCount();
}

int RequestTreeModel::columnCount(const QModelIndex &parent) const
{
    Q_UNUSED(parent)

    return 1;
}

QVariant RequestTreeModel::data(const QModelIndex &index, int role) const
{
    Node *node = nodeAt(index);
    if (node == nullptr) {
        return QVariant();
    }

    switch (role) {
    case Qt::DisplayRole:
    case NameRole:
        return node->getName();
    case IsFolderRole:
        return node->isFolder();
    case MethodRole:
        return node->isFolder() ? QString() : static_cast<Request*>(node)->getMethod();
    case NodeRole:
        return QVariant::fromValue(static_cast<QObject*>(node));
    }

    return QVariant();
}

QHash<int, QByteArray> RequestTreeModel::roleNames() const
{
    QHash<int, QByteArray> roles;
    roles[Qt::DisplayRole] = "display";
    roles[NameRole] = "name";
    roles[IsFolderRole] = "isFolder";
    roles[MethodRole] = "method";
    roles[NodeRole] = "node";

    return roles;
}

QModelIndex RequestTreeModel::indexOf(Node *node) const
{
    if (node == nullptr || node->getParentFolder() == nullptr) {
        return QModelIndex();
    }

    return createIndex(node->getParentFolder()->indexOf(node), 0, node);
}

Node* RequestTreeModel::nodeAt(const QModelIndex &index) const
{
    if (!index.isValid()) {
        return nullptr;
    }

    return static_cast<Node*>(index.internalPointer());
}

Request* RequestTreeModel::createRequest(Node *at)
{
    Request *request = new Request();
    request->setName(tr("New request"));

    Folder *folder = targetFolder(at);
    insert(folder, folder->childCount(), request);

    return request;
}

Folder* RequestTreeModel::createFolder(Node *at)
{
    Folder *newFolder = new Folder();
    newFolder->setName(tr("New folder"));

    Folder *folder = targetFolder(at);
    insert(folder, folder->childCount(), newFolder);

    return newFolder;
}

Node* RequestTreeModel::duplicate(Node *node)
{
    if (node == nullptr || node->getParentFolder() == nullptr) {
        return nullptr;
    }

    Node *copy = node->clone();
    copy->setName(tr("%1 (copy)").arg(node->getName()));

    Folder *folder = node->getParentFolder();
    insert(folder, folder->indexOf(node) + 1, copy);

    return copy;
}

void RequestTreeModel::remove(Node *node)
{
    if (node == nullptr || node->getParentFolder() == nullptr) {
        return;
    }

    Folder *folder = node->getParentFolder();
    int row = folder->indexOf(node);

    _changingStructure = true;
    beginRemoveRows(indexOf(folder), row, row);
    folder->takeChild(row);
    endRemoveRows();
    _changingStructure = false;

    node->deleteLater();
}

bool RequestTreeModel::move(Node *node, Node *target)
{
    if (node == nullptr || node == target || node->getParentFolder() == nullptr) {
        return false;
    }

    Folder *destination;
    int row;
    if (target == nullptr) {
        destination = _workspace->getRoot();
        row = destination->childCount();
    } else if (target->isFolder()) {
        destination = static_cast<Folder*>(target);
        row = destination->childCount();
    } else {
        destination = target->getParentFolder();
        row = destination->indexOf(target);
    }

    if (node->isFolder() && (destination == node || static_cast<Folder*>(node)->isAncestorOf(destination))) {
        return false;
    }

    Folder *source = node->getParentFolder();
    int sourceRow = source->indexOf(node);
    if (source == destination && (row == sourceRow || row == sourceRow + 1)) {
        return false;
    }

    _changingStructure = true;
    if (!beginMoveRows(indexOf(source), sourceRow, sourceRow, indexOf(destination), row)) {
        _changingStructure = false;
        return false;
    }

    source->takeChild(sourceRow);
    if (source == destination && row > sourceRow) {
        row--;
    }
    destination->insertChild(row, node);

    endMoveRows();
    _changingStructure = false;

    return true;
}

QVariantList RequestTreeModel::expandedIndexes() const
{
    QVariantList indexes;
    collectExpanded(_workspace->getRoot(), indexes);

    return indexes;
}

void RequestTreeModel::onNodeChanged(Node *node)
{
    if (_changingStructure || node == _workspace->getRoot()) {
        return;
    }

    QModelIndex nodeIndex = indexOf(node);
    emit dataChanged(nodeIndex, nodeIndex, {Qt::DisplayRole, NameRole, MethodRole});
}

Folder* RequestTreeModel::folderFor(const QModelIndex &index) const
{
    if (!index.isValid()) {
        return _workspace->getRoot();
    }

    Node *node = nodeAt(index);

    return node->isFolder() ? static_cast<Folder*>(node) : nullptr;
}

Folder* RequestTreeModel::targetFolder(Node *at) const
{
    if (at == nullptr) {
        return _workspace->getRoot();
    }

    if (at->isFolder()) {
        return static_cast<Folder*>(at);
    }

    return at->getParentFolder() == nullptr ? _workspace->getRoot() : at->getParentFolder();
}

QString RequestTreeModel::importInsomnia(QUrl url)
{
    InsomniaImporter importer;
    QString error;
    if (!importer.load(url.toLocalFile(), error)) {
        return tr("Import failed: %1").arg(error);
    }

    Folder *root = _workspace->getRoot();
    insert(root, root->childCount(), importer.takeFolder());

    int conflicts = _workspace->importVariables(QString(), importer.getBaseVariables());
    for (const InsomniaImporter::ImportedEnvironment &environment : importer.getEnvironments()) {
        conflicts += _workspace->importVariables(environment.name, environment.variables);
    }

    QStringList lines;
    lines.append(tr("Imported %n request(s) and %1 environment(s).", nullptr, importer.getRequestCount()).arg(importer.getEnvironments().size()));
    if (conflicts > 0) {
        lines.append(tr("%n variable(s) already existed with a different value and were kept as they were.", nullptr, conflicts));
    }
    lines.append(importer.getWarnings());

    return lines.join("\n");
}

void RequestTreeModel::insert(Folder *folder, int row, Node *node)
{
    _changingStructure = true;
    beginInsertRows(indexOf(folder), row, row);
    folder->insertChild(row, node);
    endInsertRows();
    _changingStructure = false;
}

void RequestTreeModel::collectExpanded(Folder *folder, QVariantList &indexes) const
{
    for (Node *child : folder->getChildren()) {
        if (child->isFolder() && static_cast<Folder*>(child)->isExpanded()) {
            indexes.append(QVariant::fromValue(indexOf(child)));
            collectExpanded(static_cast<Folder*>(child), indexes);
        }
    }
}
