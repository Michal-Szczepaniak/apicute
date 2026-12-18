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

#include "httpclient.h"
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QClipboard>
#include <QGuiApplication>
#include <QHttpMultiPart>
#include <QMimeDatabase>
#include <QRegularExpression>
#include "valueextractor.h"
#include "variableresolver.h"

HttpClient::HttpClient(Workspace *workspace, QObject *parent) :
    QObject(parent),
    _workspace(workspace)
{
    _manager.setRedirectPolicy(QNetworkRequest::NoLessSafeRedirectPolicy);
}

void HttpClient::send(Request *request)
{
    if (request == nullptr || request->getBusy()) {
        return;
    }

    request->setBusy(true);

    QVector<RefreshTarget> emptyTargets;
    for (const RefreshTarget &target : findRefreshTargets(request)) {
        if (target.entry.refreshWhenEmpty && target.entry.value.isEmpty()) {
            emptyTargets.append(target);
        }
    }

    if (emptyTargets.isEmpty()) {
        execute(request, true, QString());
        return;
    }

    QPointer<Request> guard(request);
    QString note = tr("Refreshed %1 first").arg(refreshedNames(emptyTargets).join(", "));
    refresh(request, emptyTargets, [this, guard, note](bool ok, QString message){
        if (guard.isNull()) {
            return;
        }

        if (!ok) {
            finish(guard, new Response(tr("Refresh failed: %1").arg(message)));
            return;
        }

        execute(guard, false, note);
    });
}

void HttpClient::refreshVariable(Environment *environment, QString name)
{
    int row = environment == nullptr ? -1 : environment->getVariables()->indexOf(name);
    if (row < 0) {
        emit refreshFinished(name, false, tr("variable not found"));
        return;
    }

    RefreshTarget target{environment, name, environment->getVariables()->getEntries()[row]};
    Request *source = _workspace->findRequest(target.entry.sourceRequest);
    if (source == nullptr) {
        emit refreshFinished(name, false, tr("source request not found"));
        return;
    }

    if (source->getBusy()) {
        return;
    }

    source->setBusy(true);

    QPointer<Request> guard(source);
    refresh(source, {target}, [this, guard, name](bool ok, QString message){
        if (!guard.isNull()) {
            guard->setBusy(false);
        }

        emit refreshFinished(name, ok, message);
    });
}

void HttpClient::execute(Request *request, bool allowRefresh, QString note)
{
    QPointer<Request> guard(request);
    dispatch(request, request, [this, guard, allowRefresh, note](Response *response){
        if (guard.isNull()) {
            delete response;
            return;
        }

        response->setNote(note);

        QVector<RefreshTarget> targets;
        if (allowRefresh && response->getStatusCode() > 0) {
            for (const RefreshTarget &target : findRefreshTargets(guard)) {
                for (const QString &status : target.entry.refreshStatuses.split(QRegularExpression("[^0-9]+"), Qt::SkipEmptyParts)) {
                    if (status.toInt() == response->getStatusCode()) {
                        targets.append(target);
                        break;
                    }
                }
            }
        }

        if (targets.isEmpty()) {
            finish(guard, response);
            return;
        }

        QString retryNote = tr("Got %1, refreshed %2 and retried").arg(response->getStatusCode()).arg(refreshedNames(targets).join(", "));
        refresh(guard, targets, [this, guard, response, retryNote](bool ok, QString message){
            if (guard.isNull()) {
                delete response;
                return;
            }

            if (!ok) {
                response->setNote(tr("Refresh failed: %1").arg(message));
                finish(guard, response);
                return;
            }

            delete response;
            execute(guard, false, retryNote);
        });
    });
}

void HttpClient::finish(Request *request, Response *response)
{
    response->setParent(request);
    request->setBusy(false);
    request->setResponse(response);
}

void HttpClient::refresh(Request *owner, QVector<RefreshTarget> targets, std::function<void(bool, QString)> callback)
{
    if (targets.isEmpty()) {
        callback(true, QString());
        return;
    }

    RefreshTarget target = targets.takeFirst();
    Request *source = _workspace->findRequest(target.entry.sourceRequest);
    if (source == nullptr) {
        callback(false, tr("source request of %1 not found").arg(target.name));
        return;
    }

    QPointer<Request> sourceGuard(source);
    dispatch(owner, source, [this, owner, targets, target, sourceGuard, callback](Response *response){
        QString error;
        QString value = ValueExtractor::extract(response, target.entry.sourceFrom, target.entry.sourcePath, error);

        if (sourceGuard.isNull()) {
            delete response;
        } else {
            response->setParent(sourceGuard);
            sourceGuard->setResponse(response);
        }

        if (!error.isEmpty()) {
            callback(false, QString("%1: %2").arg(target.name, error));
            return;
        }

        if (!target.environment.isNull()) {
            target.environment->getVariables()->setValue(target.name, value);
        }

        refresh(owner, targets, callback);
    });
}

void HttpClient::dispatch(Request *owner, Request *request, std::function<void(Response*)> callback)
{
    QString error;
    QNetworkReply *reply = createReply(request, error);
    if (reply == nullptr) {
        callback(new Response(error));
        return;
    }

    QElapsedTimer timer;
    timer.start();

    _replies.insert(owner, reply);

    QMetaObject::Connection destroyedConnection = connect(owner, &QObject::destroyed, this, [this, owner](){
        QNetworkReply *pending = _replies.take(owner);
        if (pending != nullptr) {
            pending->abort();
        }
    });

    connect(reply, &QNetworkReply::finished, this, [this, owner, reply, timer, destroyedConnection, callback](){
        reply->deleteLater();
        if (_replies.value(owner) != reply) {
            return;
        }

        _replies.remove(owner);
        disconnect(destroyedConnection);
        callback(new Response(reply, timer.elapsed()));
    });
}

QVector<HttpClient::RefreshTarget> HttpClient::findRefreshTargets(Request *request) const
{
    VariableResolver resolver(_workspace, request);
    resolver.resolveRequest(request);

    QVector<Environment*> environments;
    if (_workspace->getCurrentEnvironmentObject() != nullptr) {
        environments.append(_workspace->getCurrentEnvironmentObject());
    }
    environments.append(_workspace->getBaseEnvironment());

    QVector<RefreshTarget> targets;
    for (const QString &name : resolver.getUsed()) {
        for (Environment *environment : environments) {
            int row = environment->getVariables()->indexOf(name);
            if (row < 0) {
                continue;
            }

            const KeyValueModel::Entry &entry = environment->getVariables()->getEntries()[row];
            if (!entry.sourceRequest.isEmpty() && entry.sourceRequest != request->getId()) {
                targets.append({environment, name, entry});
            }
            break;
        }
    }

    return targets;
}

QStringList HttpClient::refreshedNames(const QVector<RefreshTarget> &targets) const
{
    QStringList names;
    for (const RefreshTarget &target : targets) {
        names.append(target.name);
    }

    return names;
}

void HttpClient::cancel(Request *request)
{
    QNetworkReply *reply = _replies.value(request);
    if (reply != nullptr) {
        reply->abort();
    }
}

QVariantMap HttpClient::preview(Request *request)
{
    if (request == nullptr) {
        return QVariantMap();
    }

    VariableResolver resolver(_workspace, request);
    QString url = buildUrl(request, resolver).toDisplayString();

    return QVariantMap{{"url", url}, {"unresolved", resolver.getUnresolved()}};
}

HttpClient::PreparedRequest HttpClient::prepare(Request *request) const
{
    VariableResolver resolver(_workspace, request);

    PreparedRequest prepared;
    prepared.url = buildUrl(request, resolver);
    prepared.method = request->getMethod().toUtf8();
    prepared.bodyType = request->getBodyType();

    switch (prepared.bodyType) {
    case Request::JsonBody:
    case Request::XmlBody:
    case Request::YamlBody:
    case Request::TextBody:
        prepared.bodyText = resolver.resolve(request->getBodyText());
        break;
    case Request::FormUrlEncodedBody:
    case Request::MultipartBody:
        prepared.fields = resolver.resolve(request->getFormFields()->getActiveEntries());
        break;
    case Request::FileBody:
        prepared.bodyFile = resolver.resolve(request->getBodyFile());
        break;
    case Request::NoBody:
        break;
    }

    bool hasContentType = false;
    for (const KeyValueModel::Entry &header : resolver.resolve(request->getHeaders()->getActiveEntries())) {
        if (header.key.compare("Content-Type", Qt::CaseInsensitive) == 0) {
            if (prepared.bodyType == Request::MultipartBody) {
                continue;
            }

            hasContentType = true;
        }

        prepared.headers.append(header);
    }

    QByteArray authorization = buildAuthorization(request, resolver);
    if (!authorization.isEmpty()) {
        prepared.headers.append({true, "Authorization", QString::fromUtf8(authorization)});
    }

    if (!hasContentType) {
        QString contentType = prepared.bodyType == Request::FileBody ? QMimeDatabase().mimeTypeForFile(prepared.bodyFile).name() : request->getDefaultContentType();
        if (!contentType.isEmpty()) {
            prepared.headers.append({true, "Content-Type", contentType});
        }
    }

    prepared.unresolved = resolver.getUnresolved();

    return prepared;
}

QNetworkReply* HttpClient::createReply(Request *request, QString &error)
{
    PreparedRequest prepared = prepare(request);

    if (!prepared.unresolved.isEmpty()) {
        error = tr("Unresolved variables: %1").arg(prepared.unresolved.join(", "));
        return nullptr;
    }

    if (!prepared.url.isValid() || prepared.url.host().isEmpty()) {
        error = tr("Invalid URL: %1").arg(prepared.url.toString());
        return nullptr;
    }

    QNetworkRequest networkRequest(prepared.url);
    networkRequest.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("apicute/" APP_VERSION));

    for (const KeyValueModel::Entry &header : prepared.headers) {
        networkRequest.setRawHeader(header.key.toUtf8(), header.value.toUtf8());
    }

    switch (prepared.bodyType) {
    case Request::NoBody:
        return _manager.sendCustomRequest(networkRequest, prepared.method);
    case Request::JsonBody:
    case Request::XmlBody:
    case Request::YamlBody:
    case Request::TextBody:
        return _manager.sendCustomRequest(networkRequest, prepared.method, prepared.bodyText.toUtf8());
    case Request::FormUrlEncodedBody:
        return _manager.sendCustomRequest(networkRequest, prepared.method, encodeForm(prepared.fields));
    case Request::MultipartBody: {
        QHttpMultiPart *multiPart = new QHttpMultiPart(QHttpMultiPart::FormDataType);
        for (const KeyValueModel::Entry &field : prepared.fields) {
            QHttpPart part;
            if (field.isFile) {
                QFile *file = new QFile(field.value, multiPart);
                if (!file->open(QIODevice::ReadOnly)) {
                    error = tr("Can't open %1: %2").arg(field.value, file->errorString());
                    delete multiPart;
                    return nullptr;
                }

                part.setHeader(QNetworkRequest::ContentDispositionHeader, QString("form-data; name=\"%1\"; filename=\"%2\"").arg(field.key, QFileInfo(field.value).fileName()));
                part.setHeader(QNetworkRequest::ContentTypeHeader, QMimeDatabase().mimeTypeForFile(field.value).name());
                part.setBodyDevice(file);
            } else {
                part.setHeader(QNetworkRequest::ContentDispositionHeader, QString("form-data; name=\"%1\"").arg(field.key));
                part.setBody(field.value.toUtf8());
            }

            multiPart->append(part);
        }

        QNetworkReply *reply = _manager.sendCustomRequest(networkRequest, prepared.method, multiPart);
        multiPart->setParent(reply);
        return reply;
    }
    case Request::FileBody: {
        QFile *file = new QFile(prepared.bodyFile);
        if (!file->open(QIODevice::ReadOnly)) {
            error = tr("Can't open %1: %2").arg(prepared.bodyFile, file->errorString());
            delete file;
            return nullptr;
        }

        QNetworkReply *reply = _manager.sendCustomRequest(networkRequest, prepared.method, file);
        file->setParent(reply);
        return reply;
    }
    }

    return nullptr;
}

QString HttpClient::copyAsCurl(Request *request)
{
    if (request == nullptr) {
        return QString();
    }

    PreparedRequest prepared = prepare(request);

    QStringList lines;
    QString method = QString::fromUtf8(prepared.method);
    if (method == "HEAD") {
        lines.append("curl --head " + quote(prepared.url.toString()));
    } else if (method == "GET" && prepared.bodyType == Request::NoBody) {
        lines.append("curl " + quote(prepared.url.toString()));
    } else {
        lines.append("curl -X " + method + " " + quote(prepared.url.toString()));
    }

    for (const KeyValueModel::Entry &header : prepared.headers) {
        lines.append("-H " + quote(header.key + ": " + header.value));
    }

    switch (prepared.bodyType) {
    case Request::JsonBody:
    case Request::XmlBody:
    case Request::YamlBody:
    case Request::TextBody:
        lines.append("--data-raw " + quote(prepared.bodyText));
        break;
    case Request::FormUrlEncodedBody:
        lines.append("--data-raw " + quote(QString::fromLatin1(encodeForm(prepared.fields))));
        break;
    case Request::MultipartBody:
        for (const KeyValueModel::Entry &field : prepared.fields) {
            if (field.isFile) {
                lines.append("-F " + quote(field.key + "=@" + field.value));
            } else {
                lines.append("--form-string " + quote(field.key + "=" + field.value));
            }
        }
        break;
    case Request::FileBody:
        lines.append("--data-binary " + quote("@" + prepared.bodyFile));
        break;
    case Request::NoBody:
        break;
    }

    QGuiApplication::clipboard()->setText(lines.join(" \\\n  "));

    if (!prepared.unresolved.isEmpty()) {
        return tr("Copied, but these variables are unresolved: %1").arg(prepared.unresolved.join(", "));
    }

    return tr("Copied as cURL");
}

QString HttpClient::quote(QString text) const
{
    return "'" + text.replace("'", "'\\''") + "'";
}

QUrl HttpClient::buildUrl(Request *request, VariableResolver &resolver) const
{
    QString url = resolver.resolve(request->getUrl()).trimmed();
    if (!url.contains("://")) {
        url.prepend("http://");
    }

    QStringList query;
    for (const KeyValueModel::Entry &param : resolver.resolve(request->getParams()->getActiveEntries())) {
        query.append(QString::fromLatin1(QUrl::toPercentEncoding(param.key) + "=" + QUrl::toPercentEncoding(param.value)));
    }

    if (!query.isEmpty()) {
        url += (url.contains('?') ? "&" : "?") + query.join('&');
    }

    return QUrl(url, QUrl::TolerantMode);
}

QByteArray HttpClient::encodeForm(const QVector<KeyValueModel::Entry> &fields) const
{
    QByteArrayList encoded;
    for (const KeyValueModel::Entry &field : fields) {
        encoded.append(QUrl::toPercentEncoding(field.key) + "=" + QUrl::toPercentEncoding(field.value));
    }

    return encoded.join('&');
}

QByteArray HttpClient::buildAuthorization(Request *request, VariableResolver &resolver) const
{
    switch (request->getAuthType()) {
    case Request::BearerAuth: {
        QString prefix = resolver.resolve(request->getAuthPrefix()).trimmed();
        QString token = resolver.resolve(request->getAuthToken());
        return (prefix.isEmpty() ? token : prefix + " " + token).toUtf8();
    }
    case Request::BasicAuth: {
        QByteArray credentials = (resolver.resolve(request->getAuthUsername()) + ":" + resolver.resolve(request->getAuthPassword())).toUtf8();
        return "Basic " + credentials.toBase64();
    }
    case Request::NoAuth:
        break;
    }

    return QByteArray();
}
