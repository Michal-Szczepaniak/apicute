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

#include "structuredtreemodel.h"
#include <QClipboard>
#include <QGuiApplication>
#include <QTimer>
#include "structuredparser.h"

StructuredTreeModel::StructuredTreeModel(QObject *parent) :
    QAbstractItemModel(parent),
    _rebuildPending(false)
{
}

QModelIndex StructuredTreeModel::index(int row, int column, const QModelIndex &parent) const
{
    StructuredItem *item = itemFor(parent);
    if (item == nullptr || column != 0 || item->childAt(row) == nullptr) {
        return QModelIndex();
    }

    return createIndex(row, column, item->childAt(row));
}

QModelIndex StructuredTreeModel::parent(const QModelIndex &index) const
{
    if (!index.isValid()) {
        return QModelIndex();
    }

    StructuredItem *parentItem = static_cast<StructuredItem*>(index.internalPointer())->parent;
    if (parentItem == nullptr || parentItem == _root.get()) {
        return QModelIndex();
    }

    return createIndex(parentItem->row, 0, parentItem);
}

int StructuredTreeModel::rowCount(const QModelIndex &parent) const
{
    if (parent.column() > 0) {
        return 0;
    }

    StructuredItem *item = itemFor(parent);

    return item == nullptr ? 0 : item->childCount();
}

int StructuredTreeModel::columnCount(const QModelIndex &parent) const
{
    Q_UNUSED(parent)

    return 1;
}

QVariant StructuredTreeModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid()) {
        return QVariant();
    }

    StructuredItem *item = static_cast<StructuredItem*>(index.internalPointer());
    switch (role) {
    case Qt::DisplayRole:
    case KeyRole:
        return item->parent != nullptr && item->parent->type == StructuredItem::Array ? QString("[%1]").arg(item->row) : item->key;
    case ValueRole:
        return item->value;
    case TypeRole:
        return item->typeName();
    case ChildCountRole:
        return item->childCount();
    case PathRole:
        return item->path();
    }

    return QVariant();
}

QHash<int, QByteArray> StructuredTreeModel::roleNames() const
{
    QHash<int, QByteArray> roles;
    roles[Qt::DisplayRole] = "display";
    roles[KeyRole] = "key";
    roles[ValueRole] = "value";
    roles[TypeRole] = "type";
    roles[ChildCountRole] = "childCount";

    return roles;
}

QString StructuredTreeModel::getText() const
{
    return _text;
}

void StructuredTreeModel::setText(QString text)
{
    if (_text == text) {
        return;
    }

    _text = text;
    scheduleRebuild();

    emit textChanged();
}

QString StructuredTreeModel::getFormat() const
{
    return _format;
}

void StructuredTreeModel::setFormat(QString format)
{
    if (_format == format) {
        return;
    }

    _format = format;
    scheduleRebuild();

    emit formatChanged();
}

QString StructuredTreeModel::getError() const
{
    return _error;
}

QVariantMap StructuredTreeModel::itemAt(const QModelIndex &index) const
{
    StructuredItem *item = itemFor(index);
    if (item == nullptr || !index.isValid()) {
        return QVariantMap();
    }

    return QVariantMap{{"key", item->key}, {"value", item->value}, {"path", item->path()}};
}

QString StructuredTreeModel::pathAt(const QModelIndex &index) const
{
    return index.isValid() ? static_cast<StructuredItem*>(index.internalPointer())->path() : QString();
}

QModelIndex StructuredTreeModel::indexForPath(QString path) const
{
    if (_root == nullptr || path.isEmpty()) {
        return QModelIndex();
    }

    const StructuredItem *item = _root->find(path);
    if (item == nullptr || item == _root.get()) {
        return QModelIndex();
    }

    return createIndex(item->row, 0, const_cast<StructuredItem*>(item));
}

void StructuredTreeModel::copy(QString text) const
{
    QGuiApplication::clipboard()->setText(text);
}

void StructuredTreeModel::scheduleRebuild()
{
    if (_rebuildPending) {
        return;
    }

    _rebuildPending = true;
    QTimer::singleShot(0, this, &StructuredTreeModel::rebuild);
}

void StructuredTreeModel::rebuild()
{
    _rebuildPending = false;

    beginResetModel();
    _root.reset();
    QString error;
    if (!_text.isEmpty() && !_format.isEmpty()) {
        _root = StructuredParser::parse(_text, _format, error);
    }

    if (_root != nullptr && _root->childCount() == 0) {
        std::unique_ptr<StructuredItem> wrapper = std::make_unique<StructuredItem>();
        StructuredItem *value = wrapper->addChild(QString(), _root->type);
        value->value = _root->value;
        _root = std::move(wrapper);
    }
    endResetModel();

    if (_error != error) {
        _error = error;

        emit errorChanged();
    }
}

StructuredItem* StructuredTreeModel::itemFor(const QModelIndex &index) const
{
    if (!index.isValid()) {
        return _root.get();
    }

    return static_cast<StructuredItem*>(index.internalPointer());
}
