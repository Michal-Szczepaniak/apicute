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

#include "workspace.h"
#include <algorithm>
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSettings>
#include <QStandardPaths>
#include "request.h"

static const QString WorkspaceFile = QStringLiteral("workspace.json");
static const QString FolderFile = QStringLiteral("folder.json");
static const QString EnvironmentsFile = QStringLiteral("environments.json");

Workspace::Workspace(QObject *parent) :
    QObject(parent),
    _root(new Folder(this)),
    _baseEnvironment(nullptr),
    _currentEnvironment(-1),
    _revision(0),
    _missingIds(false)
{
    _baseEnvironment = createEnvironment();

    _saveTimer.setInterval(500);
    _saveTimer.setSingleShot(true);
    connect(&_saveTimer, &QTimer::timeout, this, &Workspace::save);
    connect(_root, &Node::nodeChanged, this, &Workspace::onNodeChanged);
}

Workspace::~Workspace()
{
    if (_saveTimer.isActive()) {
        save();
    }
}

Folder* Workspace::getRoot() const
{
    return _root;
}

QString Workspace::getPath() const
{
    return _path;
}

QString Workspace::getName() const
{
    return QDir(_path).dirName();
}

void Workspace::openLast()
{
    QString defaultPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/default";
    if (!open(QSettings().value("workspace", defaultPath).toString())) {
        open(defaultPath);
    }
}

bool Workspace::open(QString path)
{
    path = QDir::cleanPath(path);
    if (path.isEmpty() || !QDir().mkpath(path)) {
        return false;
    }

    if (_saveTimer.isActive()) {
        save();
    }

    emit rootAboutToChange();

    delete _root;
    _root = new Folder(this);
    _path = path;
    _missingIds = false;
    loadFolder(_root, _path, WorkspaceFile);
    applyExpanded(_root, QString(), QSettings().value(getExpandedKey()).toStringList());
    connect(_root, &Node::nodeChanged, this, &Workspace::onNodeChanged);
    loadEnvironments();

    emit rootChanged();
    emit pathChanged();
    emit environmentsChanged();
    emit currentEnvironmentChanged();
    onNodeChanged();
    _saveTimer.stop();

    if (_missingIds) {
        save();
    }

    QSettings().setValue("workspace", _path);

    return true;
}

Environment* Workspace::getBaseEnvironment() const
{
    return _baseEnvironment;
}

QList<QObject*> Workspace::getEnvironments() const
{
    QList<QObject*> environments;
    for (Environment *environment : _environments) {
        environments.append(environment);
    }

    return environments;
}

int Workspace::getCurrentEnvironment() const
{
    return _currentEnvironment;
}

void Workspace::setCurrentEnvironment(int currentEnvironment)
{
    if (currentEnvironment < -1 || currentEnvironment >= _environments.size() || _currentEnvironment == currentEnvironment) {
        return;
    }

    _currentEnvironment = currentEnvironment;

    emit currentEnvironmentChanged();
    onEnvironmentModified();
}

Environment* Workspace::getCurrentEnvironmentObject() const
{
    return _environments.value(_currentEnvironment, nullptr);
}

int Workspace::getRevision() const
{
    return _revision;
}

bool Workspace::openUrl(QUrl url)
{
    return open(url.toLocalFile());
}

void Workspace::save()
{
    _saveTimer.stop();
    if (_path.isEmpty()) {
        return;
    }

    QSet<QString> written;
    saveFolder(_root, _path, WorkspaceFile, written);

    QString environmentsPath = QDir(_path).filePath(EnvironmentsFile);
    writeJson(environmentsPath, environmentsToJson());
    written.insert(environmentsPath);

    cleanup(_path, written);
}

Environment* Workspace::addEnvironment(QString name)
{
    Environment *environment = createEnvironment();
    environment->setName(name);
    _environments.append(environment);

    emit environmentsChanged();
    onEnvironmentModified();

    return environment;
}

void Workspace::removeEnvironment(int index)
{
    if (index < 0 || index >= _environments.size()) {
        return;
    }

    Environment *environment = _environments.takeAt(index);
    if (_currentEnvironment == index) {
        _currentEnvironment = -1;
    } else if (_currentEnvironment > index) {
        _currentEnvironment--;
    }

    emit environmentsChanged();
    emit currentEnvironmentChanged();
    onEnvironmentModified();

    environment->deleteLater();
}

void Workspace::setExpanded(Node *node, bool expanded)
{
    if (node == nullptr || !node->isFolder() || static_cast<Folder*>(node)->isExpanded() == expanded) {
        return;
    }

    static_cast<Folder*>(node)->setExpanded(expanded);

    QStringList expandedFolders;
    collectExpanded(_root, QString(), expandedFolders);
    QSettings().setValue(getExpandedKey(), expandedFolders);
}

void Workspace::onNodeChanged()
{
    _revision++;

    emit revisionChanged();
    _saveTimer.start();
}

void Workspace::onEnvironmentModified()
{
    onNodeChanged();
}

void Workspace::loadEnvironments()
{
    delete _baseEnvironment;
    qDeleteAll(_environments);
    _environments.clear();

    QJsonObject json = readJson(QDir(_path).filePath(EnvironmentsFile));

    _baseEnvironment = createEnvironment();
    _baseEnvironment->fromJson(json["base"].toObject());
    _baseEnvironment->setName(tr("Base environment"));

    for (const QJsonValue &value : json["environments"].toArray()) {
        Environment *environment = createEnvironment();
        environment->fromJson(value.toObject());
        _environments.append(environment);
    }

    _currentEnvironment = json["current"].toInt(-1);
    if (_currentEnvironment >= _environments.size()) {
        _currentEnvironment = -1;
    }
}

QJsonObject Workspace::environmentsToJson() const
{
    QJsonObject base = _baseEnvironment->toJson();
    base.remove("name");

    QJsonArray environments;
    for (Environment *environment : _environments) {
        environments.append(environment->toJson());
    }

    QJsonObject json;
    json["base"] = base;
    json["environments"] = environments;
    json["current"] = _currentEnvironment;

    return json;
}

Environment* Workspace::createEnvironment()
{
    Environment *environment = new Environment(this);
    connect(environment, &Environment::modified, this, &Workspace::onEnvironmentModified);
    connect(environment, &Environment::nameChanged, this, &Workspace::environmentsChanged);

    return environment;
}

int Workspace::importVariables(QString environmentName, const QVector<KeyValueModel::Entry> &variables)
{
    Environment *environment = environmentName.isEmpty() ? _baseEnvironment : nullptr;
    for (Environment *existing : _environments) {
        if (environment == nullptr && existing->getName() == environmentName) {
            environment = existing;
        }
    }

    if (environment == nullptr) {
        environment = addEnvironment(environmentName);
    }

    QVector<KeyValueModel::Entry> entries = environment->getVariables()->getEntries();
    int conflicts = 0;
    for (const KeyValueModel::Entry &variable : variables) {
        auto existing = std::find_if(entries.cbegin(), entries.cend(), [&variable](const KeyValueModel::Entry &entry){
            return entry.key == variable.key;
        });

        if (existing == entries.cend()) {
            entries.append(variable);
        } else if (existing->value != variable.value) {
            conflicts++;
        }
    }

    environment->getVariables()->setEntries(entries);

    return conflicts;
}

QVariantList Workspace::requestList() const
{
    QVariantList requests;
    collectRequests(_root, QString(), requests);

    return requests;
}

Request* Workspace::findRequest(QString id) const
{
    return id.isEmpty() ? nullptr : findRequest(_root, id);
}

void Workspace::collectRequests(Folder *folder, QString prefix, QVariantList &requests) const
{
    for (Node *child : folder->getChildren()) {
        QString name = prefix.isEmpty() ? child->getName() : prefix + " / " + child->getName();
        if (child->isFolder()) {
            collectRequests(static_cast<Folder*>(child), name, requests);
        } else {
            Request *request = static_cast<Request*>(child);
            requests.append(QVariantMap{{"id", request->getId()}, {"name", request->getMethod() + "  " + name}});
        }
    }
}

Request* Workspace::findRequest(Folder *folder, QString id) const
{
    for (Node *child : folder->getChildren()) {
        if (child->isFolder()) {
            Request *found = findRequest(static_cast<Folder*>(child), id);
            if (found != nullptr) {
                return found;
            }
        } else if (static_cast<Request*>(child)->getId() == id) {
            return static_cast<Request*>(child);
        }
    }

    return nullptr;
}

QVariant Workspace::getState(QString key) const
{
    return QSettings().value(getStateKey(key));
}

void Workspace::setState(QString key, QVariant value)
{
    QSettings().setValue(getStateKey(key), value);
}

QString Workspace::getStateKey(QString key) const
{
    return "state/" + QCryptographicHash::hash(_path.toUtf8(), QCryptographicHash::Md5).toHex() + "/" + key;
}

QString Workspace::getExpandedKey() const
{
    return "expanded/" + QCryptographicHash::hash(_path.toUtf8(), QCryptographicHash::Md5).toHex();
}

void Workspace::collectExpanded(Folder *folder, QString prefix, QStringList &expanded) const
{
    for (Node *child : folder->getChildren()) {
        if (!child->isFolder()) {
            continue;
        }

        QString path = prefix + "/" + child->getName();
        if (static_cast<Folder*>(child)->isExpanded()) {
            expanded.append(path);
        }

        collectExpanded(static_cast<Folder*>(child), path, expanded);
    }
}

void Workspace::applyExpanded(Folder *folder, QString prefix, const QStringList &expanded)
{
    for (Node *child : folder->getChildren()) {
        if (!child->isFolder()) {
            continue;
        }

        QString path = prefix + "/" + child->getName();
        static_cast<Folder*>(child)->setExpanded(expanded.contains(path));
        applyExpanded(static_cast<Folder*>(child), path, expanded);
    }
}

void Workspace::loadFolder(Folder *folder, QString dirPath, QString metaFile)
{
    QDir dir(dirPath);
    QJsonObject meta = readJson(dir.filePath(metaFile));
    if (folder != _root) {
        folder->fromJson(meta);
    }

    QStringList found;
    for (const QString &entry : dir.entryList({"*.json"}, QDir::Files, QDir::Name)) {
        if (entry != WorkspaceFile && entry != FolderFile && entry != EnvironmentsFile) {
            found.append(entry);
        }
    }
    for (const QString &entry : dir.entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name)) {
        if (QFile::exists(dir.filePath(entry + "/" + FolderFile))) {
            found.append(entry);
        }
    }

    QStringList entries;
    for (const QJsonValue &value : meta["order"].toArray()) {
        if (found.contains(value.toString()) && !entries.contains(value.toString())) {
            entries.append(value.toString());
        }
    }
    for (const QString &entry : found) {
        if (!entries.contains(entry)) {
            entries.append(entry);
        }
    }

    for (const QString &entry : entries) {
        QFileInfo info(dir.filePath(entry));
        Node *node;
        if (info.isDir()) {
            Folder *child = new Folder();
            loadFolder(child, info.filePath(), FolderFile);
            node = child;
        } else {
            Request *request = new Request();
            request->fromJson(readJson(info.filePath()));
            _missingIds = _missingIds || !request->hadId();
            node = request;
        }

        if (node->getName().isEmpty()) {
            node->setName(info.completeBaseName());
        }

        folder->insertChild(folder->childCount(), node);
    }
}

void Workspace::saveFolder(Folder *folder, QString dirPath, QString metaFile, QSet<QString> &written)
{
    QDir dir(dirPath);
    dir.mkpath(".");

    QSet<QString> used = {"workspace", "folder", "environments"};
    QJsonArray order;
    for (Node *child : folder->getChildren()) {
        QString name = uniqueName(sanitize(child->getName()), used);
        if (child->isFolder()) {
            QString childPath = dir.filePath(name);
            saveFolder(static_cast<Folder*>(child), childPath, FolderFile, written);
            written.insert(childPath);
            order.append(name);
        } else {
            QString filePath = dir.filePath(name + ".json");
            writeJson(filePath, child->toJson());
            written.insert(filePath);
            order.append(name + ".json");
        }
    }

    QJsonObject meta = folder == _root ? QJsonObject() : folder->toJson();
    meta["order"] = order;

    QString metaPath = dir.filePath(metaFile);
    writeJson(metaPath, meta);
    written.insert(metaPath);
}

void Workspace::cleanup(QString dirPath, const QSet<QString> &written)
{
    QDir dir(dirPath);
    for (const QFileInfo &info : dir.entryInfoList({"*.json"}, QDir::Files)) {
        if (!written.contains(info.filePath())) {
            QFile::remove(info.filePath());
        }
    }

    for (const QFileInfo &info : dir.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot)) {
        if (written.contains(info.filePath())) {
            cleanup(info.filePath(), written);
        } else if (QFile::exists(info.filePath() + "/" + FolderFile)) {
            cleanup(info.filePath(), written);
            dir.rmdir(info.fileName());
        }
    }
}

QJsonObject Workspace::readJson(QString path) const
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return QJsonObject();
    }

    return QJsonDocument::fromJson(file.readAll()).object();
}

void Workspace::writeJson(QString path, const QJsonObject &json) const
{
    QByteArray data = QJsonDocument(json).toJson(QJsonDocument::Indented);

    QFile existing(path);
    if (existing.open(QIODevice::ReadOnly) && existing.readAll() == data) {
        return;
    }
    existing.close();

    QSaveFile file(path);
    if (file.open(QIODevice::WriteOnly)) {
        file.write(data);
        file.commit();
    }
}

QString Workspace::sanitize(QString name) const
{
    name.replace(QRegularExpression("[/\\\\:*?\"<>|\\x00-\\x1f]"), "_");
    name = name.trimmed();
    while (name.startsWith('.')) {
        name.remove(0, 1);
    }

    return name.isEmpty() ? QString("untitled") : name;
}

QString Workspace::uniqueName(QString name, QSet<QString> &used) const
{
    QString candidate = name;
    for (int i = 2; used.contains(candidate.toLower()); i++) {
        candidate = QString("%1 (%2)").arg(name).arg(i);
    }

    used.insert(candidate.toLower());

    return candidate;
}
