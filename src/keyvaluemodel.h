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

#ifndef KEYVALUEMODEL_H
#define KEYVALUEMODEL_H

#include <QAbstractListModel>
#include <QJsonArray>
#include <QUrl>
#include <QVariantMap>
#include <QVector>

class KeyValueModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(int count READ getCount NOTIFY countChanged)
public:
    enum KeyValueRoles {
        ActiveRole = Qt::UserRole + 1,
        KeyRole,
        ValueRole,
        IsFileRole,
        HasSourceRole
    };

    struct Entry {
        bool active = true;
        QString key;
        QString value;
        bool isFile = false;
        QString sourceRequest;
        QString sourceFrom = "body";
        QString sourcePath;
        QString refreshStatuses = "401";
        bool refreshWhenEmpty = true;
    };

    explicit KeyValueModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    bool setData(const QModelIndex &index, const QVariant &value, int role) override;
    Qt::ItemFlags flags(const QModelIndex &index) const override;
    QHash<int, QByteArray> roleNames() const override;

    int getCount() const;
    const QVector<Entry>& getEntries() const;
    QVector<Entry> getActiveEntries() const;
    void setEntries(QVector<Entry> entries);
    QJsonArray toJson() const;
    void fromJson(const QJsonArray &json);
    int indexOf(QString key) const;
    void setValue(QString key, QString value);

    Q_INVOKABLE void append(QString key = QString(), QString value = QString());
    Q_INVOKABLE void remove(int row);
    Q_INVOKABLE void setIsFile(int row, bool isFile);
    Q_INVOKABLE void setFileValue(int row, QUrl url);
    Q_INVOKABLE QVariantMap getSource(int row) const;
    Q_INVOKABLE void setSource(int row, QVariantMap source);

signals:
    void countChanged();
    void modified();

private:
    QVector<Entry> _entries;
};

#endif // KEYVALUEMODEL_H
