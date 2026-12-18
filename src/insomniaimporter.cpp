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


#include "insomniaimporter.h"
#include <algorithm>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <yaml-cpp/yaml.h>

static QVariant yamlToVariant(const YAML::Node &node)
{
    switch (node.Type()) {
    case YAML::NodeType::Map: {
        QVariantMap map;
        for (YAML::const_iterator iterator = node.begin(); iterator != node.end(); ++iterator) {
            map.insert(QString::fromStdString(iterator->first.as<std::string>()), yamlToVariant(iterator->second));
        }
        return map;
    }
    case YAML::NodeType::Sequence: {
        QVariantList list;
        for (YAML::const_iterator iterator = node.begin(); iterator != node.end(); ++iterator) {
            list.append(yamlToVariant(*iterator));
        }
        return list;
    }
    case YAML::NodeType::Scalar:
        return QString::fromStdString(node.Scalar());
    case YAML::NodeType::Null:
    case YAML::NodeType::Undefined:
        break;
    }

    return QVariant();
}

InsomniaImporter::~InsomniaImporter()
{
    delete _folder;
}

bool InsomniaImporter::load(QString path, QString &error)
{
    QVariant document = readFile(path, error);
    if (!error.isEmpty()) {
        return false;
    }

    QVariantMap map = document.toMap();
    if (map.contains("resources")) {
        loadV4(map["resources"].toList());
    } else if (map["type"].toString().endsWith(".insomnia.rest/5.0")) {
        loadV5(map);
    } else {
        error = tr("Not an Insomnia export (expected v4 JSON or v5 YAML)");
        return false;
    }

    if (_templateTags > 0) {
        _warnings.append(tr("%n template tag(s) like {% response %} can't be converted and were left as text", nullptr, _templateTags));
    }

    return true;
}

Folder* InsomniaImporter::takeFolder()
{
    Folder *folder = _folder;
    _folder = nullptr;

    return folder;
}

const QVector<KeyValueModel::Entry>& InsomniaImporter::getBaseVariables() const
{
    return _baseVariables;
}

const QVector<InsomniaImporter::ImportedEnvironment>& InsomniaImporter::getEnvironments() const
{
    return _environments;
}

const QStringList& InsomniaImporter::getWarnings() const
{
    return _warnings;
}

int InsomniaImporter::getRequestCount() const
{
    return _requestCount;
}

QVariant InsomniaImporter::readFile(QString path, QString &error) const
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        error = file.errorString();
        return QVariant();
    }

    QByteArray data = file.readAll();
    if (data.trimmed().startsWith('{')) {
        QJsonParseError parseError;
        QJsonDocument document = QJsonDocument::fromJson(data, &parseError);
        if (parseError.error != QJsonParseError::NoError) {
            error = parseError.errorString();
        }
        return document.toVariant();
    }

    try {
        return yamlToVariant(YAML::Load(data.toStdString()));
    } catch (const YAML::Exception &exception) {
        error = QString::fromStdString(exception.what());
    }

    return QVariant();
}

void InsomniaImporter::loadV4(const QVariantList &resources)
{
    QString workspaceId;
    QString workspaceName;
    QMultiHash<QString, QVariantMap> byParent;
    QHash<QString, QVariantMap> environments;

    for (const QVariant &resource : resources) {
        QVariantMap map = resource.toMap();
        QString type = map["_type"].toString();
        if (type == "workspace" && workspaceId.isEmpty()) {
            workspaceId = map["_id"].toString();
            workspaceName = map["name"].toString();
        } else if (type == "environment") {
            environments.insert(map["_id"].toString(), map);
        } else if (type == "request" || type == "request_group") {
            byParent.insert(map["parentId"].toString(), map);
        } else if (type == "websocket_request" || type == "grpc_request") {
            _warnings.append(tr("Skipped %1 \"%2\"").arg(type, map["name"].toString()));
        }
    }

    _folder = new Folder();
    _folder->setName(workspaceName.isEmpty() ? tr("Insomnia") : workspaceName);
    loadV4Children(_folder, workspaceId, byParent);

    QString baseId;
    for (const QVariantMap &environment : environments) {
        if (environment["parentId"].toString() == workspaceId) {
            baseId = environment["_id"].toString();
            _baseVariables = convertData(environment["data"]);
            break;
        }
    }

    QVector<QVariantMap> subEnvironments;
    for (const QVariantMap &environment : environments) {
        if (!baseId.isEmpty() && environment["parentId"].toString() == baseId) {
            subEnvironments.append(environment);
        }
    }

    std::sort(subEnvironments.begin(), subEnvironments.end(), [](const QVariantMap &a, const QVariantMap &b){
        return a["metaSortKey"].toDouble() < b["metaSortKey"].toDouble();
    });

    for (const QVariantMap &environment : subEnvironments) {
        _environments.append({environment["name"].toString(), convertData(environment["data"])});
    }
}

void InsomniaImporter::loadV4Children(Folder *folder, QString parentId, const QMultiHash<QString, QVariantMap> &byParent)
{
    QList<QVariantMap> children = byParent.values(parentId);
    std::reverse(children.begin(), children.end());
    std::stable_sort(children.begin(), children.end(), [](const QVariantMap &a, const QVariantMap &b){
        return a["metaSortKey"].toDouble() < b["metaSortKey"].toDouble();
    });

    for (const QVariantMap &child : children) {
        if (child["_type"].toString() == "request_group") {
            Folder *childFolder = createFolder(child);
            folder->insertChild(folder->childCount(), childFolder);
            loadV4Children(childFolder, child["_id"].toString(), byParent);
        } else {
            folder->insertChild(folder->childCount(), createRequest(child));
        }
    }
}

void InsomniaImporter::loadV5(const QVariantMap &document)
{
    _folder = new Folder();
    _folder->setName(document["name"].toString().isEmpty() ? tr("Insomnia") : document["name"].toString());
    loadV5Children(_folder, document["collection"].toList());

    QVariantMap environments = document["environments"].toMap();
    _baseVariables = convertData(environments["data"]);
    for (const QVariant &environment : environments["subEnvironments"].toList()) {
        QVariantMap map = environment.toMap();
        _environments.append({map["name"].toString(), convertData(map["data"])});
    }
}

void InsomniaImporter::loadV5Children(Folder *folder, const QVariantList &items)
{
    QVariantList sorted = items;
    std::stable_sort(sorted.begin(), sorted.end(), [](const QVariant &a, const QVariant &b){
        return a.toMap()["meta"].toMap()["sortKey"].toDouble() < b.toMap()["meta"].toMap()["sortKey"].toDouble();
    });

    for (const QVariant &item : sorted) {
        QVariantMap map = item.toMap();
        QString id = map["meta"].toMap()["id"].toString();

        if (map.contains("children") || id.startsWith("fld_")) {
            Folder *childFolder = createFolder(map);
            folder->insertChild(folder->childCount(), childFolder);
            loadV5Children(childFolder, map["children"].toList());
        } else if (id.startsWith("ws-req") || id.startsWith("greq") || id.startsWith("mcp")) {
            _warnings.append(tr("Skipped \"%1\" (only HTTP requests are supported)").arg(map["name"].toString()));
        } else {
            folder->insertChild(folder->childCount(), createRequest(map));
        }
    }
}

Folder* InsomniaImporter::createFolder(const QVariantMap &item)
{
    Folder *folder = new Folder();
    folder->setName(item["name"].toString());

    folder->getVariables()->setEntries(convertData(item["environment"]));

    QVariantMap authentication = item["authentication"].toMap();
    if (!item["headers"].toList().isEmpty() || (!authentication.isEmpty() && authentication["type"].toString() != "none")) {
        _warnings.append(tr("Folder \"%1\" has headers or auth, which folders don't support yet").arg(folder->getName()));
    }

    return folder;
}

Request* InsomniaImporter::createRequest(const QVariantMap &item)
{
    _requestCount++;

    QString name = item["name"].toString();
    QVariantMap body = item["body"].toMap();
    QString mimeType = body["mimeType"].toString().section(';', 0, 0).trimmed().toLower();

    QJsonObject jsonBody;
    if (mimeType == "application/x-www-form-urlencoded") {
        jsonBody["type"] = "form-urlencoded";
        jsonBody["fields"] = convertEntries(body["params"]);
    } else if (mimeType == "multipart/form-data") {
        jsonBody["type"] = "multipart";
        jsonBody["fields"] = convertEntries(body["params"]);
    } else if (!body["fileName"].toString().isEmpty()) {
        jsonBody["type"] = "file";
        jsonBody["file"] = body["fileName"].toString();
    } else if (body.contains("text") || !mimeType.isEmpty()) {
        QString type = "text";
        if (mimeType.contains("json")) {
            type = "json";
        } else if (mimeType.contains("xml")) {
            type = "xml";
        } else if (mimeType.contains("yaml")) {
            type = "yaml";
        }
        jsonBody["type"] = type;
        jsonBody["text"] = convertTemplate(body["text"].toString());
    } else {
        jsonBody["type"] = "none";
    }

    QVariantMap authentication = item["authentication"].toMap();
    QString authType = authentication["type"].toString();
    QJsonObject auth;
    auth["type"] = "none";
    if (authentication["disabled"].toString() != "true" && !authentication["disabled"].toBool()) {
        if (authType == "bearer") {
            auth["type"] = "bearer";
            auth["token"] = convertTemplate(authentication["token"].toString());
            auth["prefix"] = authentication.contains("prefix") && !authentication["prefix"].toString().isEmpty() ? authentication["prefix"].toString() : QString("Bearer");
        } else if (authType == "basic") {
            auth["type"] = "basic";
            auth["username"] = convertTemplate(authentication["username"].toString());
            auth["password"] = convertTemplate(authentication["password"].toString());
        } else if (!authType.isEmpty() && authType != "none") {
            _warnings.append(tr("\"%1\" uses %2 auth, which isn't supported").arg(name, authType));
        }
    }

    QJsonObject json;
    json["name"] = name;
    json["method"] = item["method"].toString().isEmpty() ? QString("GET") : item["method"].toString().toUpper();
    json["url"] = convertTemplate(item["url"].toString());
    json["params"] = convertEntries(item["parameters"]);
    json["headers"] = convertEntries(item["headers"]);
    json["body"] = jsonBody;
    json["auth"] = auth;

    Request *request = new Request();
    request->fromJson(json);

    return request;
}

QJsonArray InsomniaImporter::convertEntries(const QVariant &entries)
{
    QJsonArray array;
    for (const QVariant &entry : entries.toList()) {
        QVariantMap map = entry.toMap();
        bool isFile = map["type"].toString() == "file";

        QJsonObject object;
        object["name"] = convertTemplate(map["name"].toString());
        object["value"] = isFile ? map["fileName"].toString() : convertTemplate(map["value"].toString());
        if (map["disabled"].toString() == "true" || map["disabled"].toBool()) {
            object["disabled"] = true;
        }
        if (isFile) {
            object["file"] = true;
        }
        array.append(object);
    }

    return array;
}

QVector<KeyValueModel::Entry> InsomniaImporter::convertData(const QVariant &data)
{
    QVector<KeyValueModel::Entry> entries;
    flatten(QString(), data, entries);

    return entries;
}

void InsomniaImporter::flatten(QString prefix, const QVariant &value, QVector<KeyValueModel::Entry> &entries)
{
    if (value.typeId() == QMetaType::QVariantMap) {
        QVariantMap map = value.toMap();
        for (auto iterator = map.cbegin(); iterator != map.cend(); ++iterator) {
            flatten(prefix.isEmpty() ? iterator.key() : prefix + "." + iterator.key(), iterator.value(), entries);
        }
        return;
    }

    if (prefix.isEmpty()) {
        return;
    }

    KeyValueModel::Entry entry;
    entry.key = prefix;
    if (value.typeId() == QMetaType::QVariantList) {
        entry.value = QString::fromUtf8(QJsonDocument(QJsonArray::fromVariantList(value.toList())).toJson(QJsonDocument::Compact));
    } else {
        entry.value = convertTemplate(value.toString());
    }
    entries.append(entry);
}

QString InsomniaImporter::convertTemplate(QString text)
{
    static const QRegularExpression variable("\\{\\{\\s*_\\.([^{}\\s]+)\\s*\\}\\}");
    static const QRegularExpression tag("\\{%.*?%\\}");

    if (text.contains(tag)) {
        _templateTags++;
    }

    return text.replace(variable, "{{\\1}}");
}
