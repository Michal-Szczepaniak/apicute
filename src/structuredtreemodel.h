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

#ifndef STRUCTUREDTREEMODEL_H
#define STRUCTUREDTREEMODEL_H

#include <QAbstractItemModel>
#include "structureditem.h"

class StructuredTreeModel : public QAbstractItemModel
{
    Q_OBJECT
    Q_PROPERTY(QString text READ getText WRITE setText NOTIFY textChanged)
    Q_PROPERTY(QString format READ getFormat WRITE setFormat NOTIFY formatChanged)
    Q_PROPERTY(QString error READ getError NOTIFY errorChanged)
public:
    enum StructuredTreeRoles {
        KeyRole = Qt::UserRole + 1,
        ValueRole,
        TypeRole,
        ChildCountRole,
        PathRole
    };

    explicit StructuredTreeModel(QObject *parent = nullptr);

    QModelIndex index(int row, int column, const QModelIndex &parent = QModelIndex()) const override;
    QModelIndex parent(const QModelIndex &index) const override;
    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    int columnCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    QString getText() const;
    void setText(QString text);
    QString getFormat() const;
    void setFormat(QString format);
    QString getError() const;

    Q_INVOKABLE QVariantMap itemAt(const QModelIndex &index) const;
    Q_INVOKABLE QString pathAt(const QModelIndex &index) const;
    Q_INVOKABLE QModelIndex indexForPath(QString path) const;
    Q_INVOKABLE void copy(QString text) const;

signals:
    void textChanged();
    void formatChanged();
    void errorChanged();

private:
    void scheduleRebuild();
    void rebuild();
    StructuredItem* itemFor(const QModelIndex &index) const;

private:
    QString _text;
    QString _format;
    QString _error;
    std::unique_ptr<StructuredItem> _root;
    bool _rebuildPending;
};

#endif // STRUCTUREDTREEMODEL_H
