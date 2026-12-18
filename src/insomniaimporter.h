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


#ifndef INSOMNIAIMPORTER_H
#define INSOMNIAIMPORTER_H

#include <QCoreApplication>
#include <QJsonArray>
#include <QVariantMap>
#include "folder.h"
#include "keyvaluemodel.h"
#include "request.h"

class InsomniaImporter
{
    Q_DECLARE_TR_FUNCTIONS(InsomniaImporter)
public:
    struct ImportedEnvironment {
        QString name;
        QVector<KeyValueModel::Entry> variables;
    };

    ~InsomniaImporter();

    bool load(QString path, QString &error);
    Folder* takeFolder();
    const QVector<KeyValueModel::Entry>& getBaseVariables() const;
    const QVector<ImportedEnvironment>& getEnvironments() const;
    const QStringList& getWarnings() const;
    int getRequestCount() const;

private:
    QVariant readFile(QString path, QString &error) const;
    void loadV4(const QVariantList &resources);
    void loadV4Children(Folder *folder, QString parentId, const QMultiHash<QString, QVariantMap> &byParent);
    void loadV5(const QVariantMap &document);
    void loadV5Children(Folder *folder, const QVariantList &items);
    Folder* createFolder(const QVariantMap &item);
    Request* createRequest(const QVariantMap &item);
    QJsonArray convertEntries(const QVariant &entries);
    QVector<KeyValueModel::Entry> convertData(const QVariant &data);
    void flatten(QString prefix, const QVariant &value, QVector<KeyValueModel::Entry> &entries);
    QString convertTemplate(QString text);

private:
    Folder *_folder = nullptr;
    QVector<KeyValueModel::Entry> _baseVariables;
    QVector<ImportedEnvironment> _environments;
    QStringList _warnings;
    int _requestCount = 0;
    int _templateTags = 0;
};

#endif // INSOMNIAIMPORTER_H
