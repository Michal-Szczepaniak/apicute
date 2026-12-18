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

#include "node.h"
#include <QQmlEngine>

Node::Node(QObject *parent) :
    QObject(parent),
    _parentFolder(nullptr)
{
    QQmlEngine::setObjectOwnership(this, QQmlEngine::CppOwnership);
}

QString Node::getName() const
{
    return _name;
}

void Node::setName(QString name)
{
    if (_name == name) {
        return;
    }

    _name = name;

    emit nameChanged();
    notifyChanged();
}

Folder* Node::getParentFolder() const
{
    return _parentFolder;
}

void Node::setParentFolder(Folder *folder)
{
    _parentFolder = folder;
}

void Node::notifyChanged()
{
    emit nodeChanged(this);
}
