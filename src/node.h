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

#ifndef NODE_H
#define NODE_H

#include <QObject>
#include <QJsonObject>

class Folder;

class Node : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString name READ getName WRITE setName NOTIFY nameChanged)
    Q_PROPERTY(bool isFolder READ isFolder CONSTANT)
public:
    explicit Node(QObject *parent = nullptr);

    QString getName() const;
    void setName(QString name);
    Folder* getParentFolder() const;
    void setParentFolder(Folder *folder);

    virtual bool isFolder() const = 0;
    virtual QJsonObject toJson() const = 0;
    virtual void fromJson(const QJsonObject &json) = 0;
    virtual Node* clone() const = 0;

signals:
    void nameChanged();
    void nodeChanged(Node *node);

protected:
    void notifyChanged();

private:
    QString _name;
    Folder *_parentFolder;
};

#endif // NODE_H
