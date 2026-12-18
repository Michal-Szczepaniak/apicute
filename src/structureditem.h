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

#ifndef STRUCTUREDITEM_H
#define STRUCTUREDITEM_H

#include <QString>
#include <memory>
#include <vector>

struct StructuredItem
{
    enum Type {
        Object,
        Array,
        String,
        Number,
        Bool,
        Null,
        Element,
        Attribute,
        Text
    };

    StructuredItem(QString key = QString(), Type type = Null, StructuredItem *parent = nullptr, int row = 0);

    StructuredItem* addChild(QString key, Type type);
    int childCount() const;
    StructuredItem* childAt(int row) const;
    bool hasUniqueKey(const QString &name) const;
    QString path() const;
    const StructuredItem* find(QString path) const;
    QString typeName() const;

    QString key;
    QString value;
    Type type;
    StructuredItem *parent;
    int row;
    std::vector<std::unique_ptr<StructuredItem>> children;
};

#endif // STRUCTUREDITEM_H
