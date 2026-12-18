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

#include "folder.h"

Folder::Folder(QObject *parent) :
    Node(parent),
    _variables(new KeyValueModel(this)),
    _expanded(false)
{
    connect(_variables, &KeyValueModel::modified, this, &Folder::notifyChanged);
}

bool Folder::isFolder() const
{
    return true;
}

QJsonObject Folder::toJson() const
{
    QJsonObject json;
    json["name"] = getName();
    json["variables"] = _variables->toJson();

    return json;
}

void Folder::fromJson(const QJsonObject &json)
{
    setName(json["name"].toString());
    _variables->fromJson(json["variables"].toArray());
}

Node* Folder::clone() const
{
    Folder *folder = new Folder();
    folder->fromJson(toJson());

    for (Node *child : _children) {
        folder->insertChild(folder->childCount(), child->clone());
    }

    return folder;
}

int Folder::childCount() const
{
    return _children.size();
}

Node* Folder::childAt(int row) const
{
    return _children.value(row, nullptr);
}

int Folder::indexOf(Node *node) const
{
    return _children.indexOf(node);
}

const QVector<Node*>& Folder::getChildren() const
{
    return _children;
}

void Folder::insertChild(int row, Node *node)
{
    node->setParent(this);
    node->setParentFolder(this);
    connect(node, &Node::nodeChanged, this, &Node::nodeChanged);
    _children.insert(row, node);

    notifyChanged();
}

Node* Folder::takeChild(int row)
{
    Node *node = _children.takeAt(row);
    disconnect(node, &Node::nodeChanged, this, &Node::nodeChanged);
    node->setParentFolder(nullptr);
    node->setParent(nullptr);

    notifyChanged();

    return node;
}

bool Folder::isAncestorOf(Node *node) const
{
    for (Folder *folder = node->getParentFolder(); folder != nullptr; folder = folder->getParentFolder()) {
        if (folder == this) {
            return true;
        }
    }

    return false;
}

KeyValueModel* Folder::getVariables() const
{
    return _variables;
}

bool Folder::isExpanded() const
{
    return _expanded;
}

void Folder::setExpanded(bool expanded)
{
    _expanded = expanded;
}
