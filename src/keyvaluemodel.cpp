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

#include "keyvaluemodel.h"
#include <QJsonObject>

KeyValueModel::KeyValueModel(QObject *parent) : QAbstractListModel(parent)
{
}

int KeyValueModel::rowCount(const QModelIndex &parent) const
{
    if (parent.isValid()) {
        return 0;
    }

    return _entries.size();
}

QVariant KeyValueModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= _entries.size()) {
        return QVariant();
    }

    const Entry &entry = _entries[index.row()];
    switch (role) {
    case ActiveRole:
        return entry.active;
    case KeyRole:
        return entry.key;
    case ValueRole:
        return entry.value;
    case IsFileRole:
        return entry.isFile;
    case HasSourceRole:
        return !entry.sourceRequest.isEmpty();
    }

    return QVariant();
}

bool KeyValueModel::setData(const QModelIndex &index, const QVariant &value, int role)
{
    if (!index.isValid() || index.row() >= _entries.size()) {
        return false;
    }

    Entry &entry = _entries[index.row()];
    switch (role) {
    case ActiveRole:
        entry.active = value.toBool();
        break;
    case KeyRole:
        entry.key = value.toString();
        break;
    case ValueRole:
        entry.value = value.toString();
        break;
    case IsFileRole:
        entry.isFile = value.toBool();
        entry.value.clear();
        break;
    default:
        return false;
    }

    emit dataChanged(index, index, {role, ValueRole});
    emit modified();

    return true;
}

Qt::ItemFlags KeyValueModel::flags(const QModelIndex &index) const
{
    return QAbstractListModel::flags(index) | Qt::ItemIsEditable;
}

QHash<int, QByteArray> KeyValueModel::roleNames() const
{
    QHash<int, QByteArray> roles;
    roles[ActiveRole] = "active";
    roles[KeyRole] = "key";
    roles[ValueRole] = "value";
    roles[IsFileRole] = "isFile";
    roles[HasSourceRole] = "hasSource";

    return roles;
}

int KeyValueModel::getCount() const
{
    return _entries.size();
}

const QVector<KeyValueModel::Entry>& KeyValueModel::getEntries() const
{
    return _entries;
}

QVector<KeyValueModel::Entry> KeyValueModel::getActiveEntries() const
{
    QVector<Entry> entries;
    for (const Entry &entry : _entries) {
        if (entry.active && !entry.key.isEmpty()) {
            entries.append(entry);
        }
    }

    return entries;
}

void KeyValueModel::setEntries(QVector<Entry> entries)
{
    beginResetModel();
    _entries = entries;
    endResetModel();

    emit countChanged();
    emit modified();
}

QJsonArray KeyValueModel::toJson() const
{
    QJsonArray json;
    for (const Entry &entry : _entries) {
        QJsonObject object;
        object["name"] = entry.key;
        object["value"] = entry.value;
        if (!entry.active) {
            object["disabled"] = true;
        }
        if (entry.isFile) {
            object["file"] = true;
        }
        if (!entry.sourceRequest.isEmpty()) {
            object["source"] = QJsonObject{
                {"request", entry.sourceRequest},
                {"from", entry.sourceFrom},
                {"path", entry.sourcePath},
                {"statuses", entry.refreshStatuses},
                {"whenEmpty", entry.refreshWhenEmpty}
            };
        }

        json.append(object);
    }

    return json;
}

void KeyValueModel::fromJson(const QJsonArray &json)
{
    QVector<Entry> entries;
    for (const QJsonValue &value : json) {
        QJsonObject object = value.toObject();
        Entry entry;
        entry.key = object["name"].toString();
        entry.value = object["value"].toString();
        entry.active = !object["disabled"].toBool();
        entry.isFile = object["file"].toBool();

        QJsonObject source = object["source"].toObject();
        entry.sourceRequest = source["request"].toString();
        entry.sourceFrom = source["from"].toString("body");
        entry.sourcePath = source["path"].toString();
        entry.refreshStatuses = source["statuses"].toString("401");
        entry.refreshWhenEmpty = source["whenEmpty"].toBool(true);
        entries.append(entry);
    }

    setEntries(entries);
}

void KeyValueModel::append(QString key, QString value)
{
    Entry entry;
    entry.key = key;
    entry.value = value;

    beginInsertRows(QModelIndex(), _entries.size(), _entries.size());
    _entries.append(entry);
    endInsertRows();

    emit countChanged();
    emit modified();
}

void KeyValueModel::remove(int row)
{
    if (row < 0 || row >= _entries.size()) {
        return;
    }

    beginRemoveRows(QModelIndex(), row, row);
    _entries.removeAt(row);
    endRemoveRows();

    emit countChanged();
    emit modified();
}

void KeyValueModel::setIsFile(int row, bool isFile)
{
    setData(index(row), isFile, IsFileRole);
}

void KeyValueModel::setFileValue(int row, QUrl url)
{
    setData(index(row), url.toLocalFile(), ValueRole);
}

int KeyValueModel::indexOf(QString key) const
{
    for (int i = 0; i < _entries.size(); i++) {
        if (_entries[i].active && _entries[i].key == key) {
            return i;
        }
    }

    return -1;
}

void KeyValueModel::setValue(QString key, QString value)
{
    int row = indexOf(key);
    if (row >= 0) {
        setData(index(row), value, ValueRole);
    }
}

QVariantMap KeyValueModel::getSource(int row) const
{
    if (row < 0 || row >= _entries.size()) {
        return QVariantMap();
    }

    const Entry &entry = _entries[row];

    return QVariantMap{
        {"request", entry.sourceRequest},
        {"from", entry.sourceFrom},
        {"path", entry.sourcePath},
        {"statuses", entry.refreshStatuses},
        {"whenEmpty", entry.refreshWhenEmpty}
    };
}

void KeyValueModel::setSource(int row, QVariantMap source)
{
    if (row < 0 || row >= _entries.size()) {
        return;
    }

    Entry &entry = _entries[row];
    entry.sourceRequest = source["request"].toString();
    entry.sourceFrom = source["from"].toString();
    entry.sourcePath = source["path"].toString();
    entry.refreshStatuses = source["statuses"].toString();
    entry.refreshWhenEmpty = source["whenEmpty"].toBool();

    emit dataChanged(index(row), index(row), {HasSourceRole});
    emit modified();
}
