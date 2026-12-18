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

#ifndef HTTPCLIENT_H
#define HTTPCLIENT_H

#include <QObject>
#include <QHash>
#include <QNetworkAccessManager>
#include <QPointer>
#include <functional>
#include "request.h"
#include "workspace.h"

class VariableResolver;

class HttpClient : public QObject
{
    Q_OBJECT
public:
    explicit HttpClient(Workspace *workspace, QObject *parent = nullptr);

    Q_INVOKABLE void send(Request *request);
    Q_INVOKABLE void cancel(Request *request);
    Q_INVOKABLE QVariantMap preview(Request *request);
    Q_INVOKABLE void refreshVariable(Environment *environment, QString name);
    Q_INVOKABLE QString copyAsCurl(Request *request);

signals:
    void refreshFinished(QString name, bool ok, QString message);

private:
    struct PreparedRequest {
        QUrl url;
        QByteArray method;
        Request::BodyType bodyType;
        QVector<KeyValueModel::Entry> headers;
        QString bodyText;
        QVector<KeyValueModel::Entry> fields;
        QString bodyFile;
        QStringList unresolved;
    };

    struct RefreshTarget {
        QPointer<Environment> environment;
        QString name;
        KeyValueModel::Entry entry;
    };

    void execute(Request *request, bool allowRefresh, QString note);
    void finish(Request *request, Response *response);
    void refresh(Request *owner, QVector<RefreshTarget> targets, std::function<void(bool, QString)> callback);
    void dispatch(Request *owner, Request *request, std::function<void(Response*)> callback);
    QVector<RefreshTarget> findRefreshTargets(Request *request) const;
    QStringList refreshedNames(const QVector<RefreshTarget> &targets) const;

    PreparedRequest prepare(Request *request) const;
    QNetworkReply* createReply(Request *request, QString &error);
    QString quote(QString text) const;
    QUrl buildUrl(Request *request, VariableResolver &resolver) const;
    QByteArray encodeForm(const QVector<KeyValueModel::Entry> &fields) const;
    QByteArray buildAuthorization(Request *request, VariableResolver &resolver) const;

private:
    Workspace *_workspace;
    QNetworkAccessManager _manager;
    QHash<Request*, QNetworkReply*> _replies;
};

#endif // HTTPCLIENT_H
