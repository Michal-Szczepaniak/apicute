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

#include "structureditem.h"
#include <QRegularExpression>
#include <QStringList>

static const QStringList TypeNames = {"object", "array", "string", "number", "bool", "null", "element", "attribute", "text"};

StructuredItem::StructuredItem(QString key, Type type, StructuredItem *parent, int row) :
    key(key),
    type(type),
    parent(parent),
    row(row)
{
}

StructuredItem* StructuredItem::addChild(QString key, Type type)
{
    children.push_back(std::make_unique<StructuredItem>(key, type, this, static_cast<int>(children.size())));

    return children.back().get();
}

int StructuredItem::childCount() const
{
    return static_cast<int>(children.size());
}

StructuredItem* StructuredItem::childAt(int row) const
{
    if (row < 0 || row >= childCount()) {
        return nullptr;
    }

    return children[row].get();
}

bool StructuredItem::hasUniqueKey(const QString &name) const
{
    int count = 0;
    for (const std::unique_ptr<StructuredItem> &child : children) {
        if (child->key == name && ++count > 1) {
            return false;
        }
    }

    return count == 1;
}

QString StructuredItem::path() const
{
    if (parent == nullptr) {
        return QString();
    }

    QString parentPath = parent->path();
    if (parent->type == Array || !parent->hasUniqueKey(key)) {
        return parentPath + "[" + QString::number(row) + "]";
    }

    return parentPath.isEmpty() ? key : parentPath + "." + key;
}

const StructuredItem* StructuredItem::find(QString path) const
{
    static const QRegularExpression segmentPattern("([^.\\[\\]]+)|\\[(\\d+)\\]");

    if (path.startsWith('$')) {
        path.remove(0, 1);
    }

    const StructuredItem *item = this;
    QRegularExpressionMatchIterator iterator = segmentPattern.globalMatch(path);
    while (iterator.hasNext() && item != nullptr) {
        QRegularExpressionMatch match = iterator.next();
        if (match.hasCaptured(2)) {
            item = item->childAt(match.captured(2).toInt());
            continue;
        }

        const StructuredItem *found = nullptr;
        for (const std::unique_ptr<StructuredItem> &child : item->children) {
            if (child->key == match.captured(1)) {
                found = child.get();
                break;
            }
        }

        item = found;
    }

    return item;
}

QString StructuredItem::typeName() const
{
    return TypeNames.value(type);
}
