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

#ifndef VARIABLERESOLVER_H
#define VARIABLERESOLVER_H

#include <QHash>
#include <QStringList>
#include "keyvaluemodel.h"

class Workspace;
class Node;
class Request;

class VariableResolver
{
public:
    VariableResolver(Workspace *workspace, Node *node);

    QString resolve(QString text);
    QVector<KeyValueModel::Entry> resolve(QVector<KeyValueModel::Entry> entries);
    QStringList getUnresolved() const;
    QStringList getUsed() const;
    void resolveRequest(Request *request);

private:
    void addVariables(KeyValueModel *variables);
    QString resolve(QString text, int depth);

private:
    QHash<QString, QString> _variables;
    QStringList _unresolved;
    QStringList _used;
};

#endif // VARIABLERESOLVER_H
