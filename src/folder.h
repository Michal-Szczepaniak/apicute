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

#ifndef FOLDER_H
#define FOLDER_H

#include <QVector>
#include "node.h"
#include "keyvaluemodel.h"

class Folder : public Node
{
    Q_OBJECT
    Q_PROPERTY(KeyValueModel* variables READ getVariables CONSTANT)
public:
    explicit Folder(QObject *parent = nullptr);

    bool isFolder() const override;
    QJsonObject toJson() const override;
    void fromJson(const QJsonObject &json) override;
    Node* clone() const override;

    int childCount() const;
    Node* childAt(int row) const;
    int indexOf(Node *node) const;
    const QVector<Node*>& getChildren() const;
    void insertChild(int row, Node *node);
    Node* takeChild(int row);
    bool isAncestorOf(Node *node) const;
    KeyValueModel* getVariables() const;
    bool isExpanded() const;
    void setExpanded(bool expanded);

private:
    QVector<Node*> _children;
    KeyValueModel *_variables;
    bool _expanded;
};

#endif // FOLDER_H
