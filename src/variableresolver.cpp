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

#include "variableresolver.h"
#include <QRegularExpression>
#include "workspace.h"

static const int MaxDepth = 10;
static const QRegularExpression VariablePattern("\\{\\{\\s*(?:_\\.)?([^{}\\s]+)\\s*\\}\\}");

VariableResolver::VariableResolver(Workspace *workspace, Node *node)
{
    addVariables(workspace->getBaseEnvironment()->getVariables());

    if (workspace->getCurrentEnvironmentObject() != nullptr) {
        addVariables(workspace->getCurrentEnvironmentObject()->getVariables());
    }

    QList<Folder*> folders;
    Folder *current = node == nullptr ? nullptr : node->isFolder() ? static_cast<Folder*>(node) : node->getParentFolder();
    for (; current != nullptr; current = current->getParentFolder()) {
        folders.prepend(current);
    }

    for (Folder *folder : folders) {
        addVariables(folder->getVariables());
    }
}

QString VariableResolver::resolve(QString text)
{
    return resolve(text, 0);
}

QVector<KeyValueModel::Entry> VariableResolver::resolve(QVector<KeyValueModel::Entry> entries)
{
    for (KeyValueModel::Entry &entry : entries) {
        entry.key = resolve(entry.key);
        entry.value = resolve(entry.value);
    }

    return entries;
}

QStringList VariableResolver::getUnresolved() const
{
    return _unresolved;
}

QStringList VariableResolver::getUsed() const
{
    return _used;
}

void VariableResolver::resolveRequest(Request *request)
{
    resolve(request->getUrl());
    resolve(request->getParams()->getActiveEntries());
    resolve(request->getHeaders()->getActiveEntries());

    switch (request->getAuthType()) {
    case Request::BearerAuth:
        resolve(request->getAuthPrefix());
        resolve(request->getAuthToken());
        break;
    case Request::BasicAuth:
        resolve(request->getAuthUsername());
        resolve(request->getAuthPassword());
        break;
    case Request::NoAuth:
        break;
    }

    switch (request->getBodyType()) {
    case Request::JsonBody:
    case Request::XmlBody:
    case Request::YamlBody:
    case Request::TextBody:
        resolve(request->getBodyText());
        break;
    case Request::FormUrlEncodedBody:
    case Request::MultipartBody:
        resolve(request->getFormFields()->getActiveEntries());
        break;
    case Request::FileBody:
        resolve(request->getBodyFile());
        break;
    case Request::NoBody:
        break;
    }
}

void VariableResolver::addVariables(KeyValueModel *variables)
{
    for (const KeyValueModel::Entry &entry : variables->getActiveEntries()) {
        _variables[entry.key] = entry.value;
    }
}

QString VariableResolver::resolve(QString text, int depth)
{
    QString result;
    qsizetype last = 0;

    QRegularExpressionMatchIterator iterator = VariablePattern.globalMatch(text);
    while (iterator.hasNext()) {
        QRegularExpressionMatch match = iterator.next();
        result += text.mid(last, match.capturedStart() - last);
        last = match.capturedEnd();

        QString name = match.captured(1);
        if (_variables.contains(name) && depth < MaxDepth) {
            if (!_used.contains(name)) {
                _used.append(name);
            }

            result += resolve(_variables[name], depth + 1);
            continue;
        }

        result += match.captured(0);
        if (!_unresolved.contains(name)) {
            _unresolved.append(name);
        }
    }

    result += text.mid(last);

    return result;
}
