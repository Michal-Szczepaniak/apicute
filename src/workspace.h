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

#ifndef WORKSPACE_H
#define WORKSPACE_H

#include <QObject>
#include <QSet>
#include <QTimer>
#include <QUrl>
#include "folder.h"
#include "environment.h"
#include "request.h"

class Workspace : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString path READ getPath NOTIFY pathChanged)
    Q_PROPERTY(QString name READ getName NOTIFY pathChanged)
    Q_PROPERTY(Environment* baseEnvironment READ getBaseEnvironment NOTIFY environmentsChanged)
    Q_PROPERTY(QList<QObject*> environments READ getEnvironments NOTIFY environmentsChanged)
    Q_PROPERTY(int currentEnvironment READ getCurrentEnvironment WRITE setCurrentEnvironment NOTIFY currentEnvironmentChanged)
    Q_PROPERTY(int revision READ getRevision NOTIFY revisionChanged)
public:
    explicit Workspace(QObject *parent = nullptr);
    ~Workspace();

    Folder* getRoot() const;
    QString getPath() const;
    QString getName() const;
    void openLast();
    bool open(QString path);
    Environment* getBaseEnvironment() const;
    QList<QObject*> getEnvironments() const;
    int getCurrentEnvironment() const;
    void setCurrentEnvironment(int currentEnvironment);
    Environment* getCurrentEnvironmentObject() const;
    int getRevision() const;

    Q_INVOKABLE bool openUrl(QUrl url);
    Q_INVOKABLE void save();
    Q_INVOKABLE Environment* addEnvironment(QString name);
    Q_INVOKABLE void removeEnvironment(int index);
    Q_INVOKABLE void setExpanded(Node *node, bool expanded);
    Q_INVOKABLE QVariantList requestList() const;
    Q_INVOKABLE Request* findRequest(QString id) const;
    Q_INVOKABLE QVariant getState(QString key) const;
    Q_INVOKABLE void setState(QString key, QVariant value);
    int importVariables(QString environmentName, const QVector<KeyValueModel::Entry> &variables);

signals:
    void pathChanged();
    void rootAboutToChange();
    void rootChanged();
    void environmentsChanged();
    void currentEnvironmentChanged();
    void revisionChanged();

private slots:
    void onNodeChanged();
    void onEnvironmentModified();

private:
    void loadEnvironments();
    QJsonObject environmentsToJson() const;
    Environment* createEnvironment();
    QString getExpandedKey() const;
    QString getStateKey(QString key) const;
    void collectExpanded(Folder *folder, QString prefix, QStringList &expanded) const;
    void applyExpanded(Folder *folder, QString prefix, const QStringList &expanded);
    void collectRequests(Folder *folder, QString prefix, QVariantList &requests) const;
    Request* findRequest(Folder *folder, QString id) const;
    void loadFolder(Folder *folder, QString dirPath, QString metaFile);
    void saveFolder(Folder *folder, QString dirPath, QString metaFile, QSet<QString> &written);
    void cleanup(QString dirPath, const QSet<QString> &written);
    QJsonObject readJson(QString path) const;
    void writeJson(QString path, const QJsonObject &json) const;
    QString sanitize(QString name) const;
    QString uniqueName(QString name, QSet<QString> &used) const;

private:
    QString _path;
    Folder *_root;
    Environment *_baseEnvironment;
    QList<Environment*> _environments;
    int _currentEnvironment;
    int _revision;
    bool _missingIds;
    QTimer _saveTimer;
};

#endif // WORKSPACE_H
