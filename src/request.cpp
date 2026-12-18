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

#include "request.h"
#include <QUuid>

static const QStringList BodyTypeNames = {"none", "json", "xml", "yaml", "text", "form-urlencoded", "multipart", "file"};
static const QStringList AuthTypeNames = {"none", "bearer", "basic"};

Request::Request(QObject *parent) :
    Node(parent),
    _id(QUuid::createUuid().toString(QUuid::WithoutBraces)),
    _hadId(false),
    _method("GET"),
    _params(new KeyValueModel(this)),
    _headers(new KeyValueModel(this)),
    _bodyType(NoBody),
    _formFields(new KeyValueModel(this)),
    _authType(NoAuth),
    _authPrefix("Bearer"),
    _response(nullptr),
    _busy(false)
{
    connect(_params, &KeyValueModel::modified, this, &Request::notifyChanged);
    connect(_headers, &KeyValueModel::modified, this, &Request::notifyChanged);
    connect(_formFields, &KeyValueModel::modified, this, &Request::notifyChanged);
}

bool Request::isFolder() const
{
    return false;
}

QJsonObject Request::toJson() const
{
    QJsonObject json;
    json["id"] = _id;
    json["name"] = getName();
    json["method"] = _method;
    json["url"] = _url;
    json["params"] = _params->toJson();
    json["headers"] = _headers->toJson();

    QJsonObject body;
    body["type"] = bodyTypeToString(_bodyType);
    if (!_bodyText.isEmpty()) {
        body["text"] = _bodyText;
    }
    if (!_bodyFile.isEmpty()) {
        body["file"] = _bodyFile;
    }
    if (_formFields->getCount() > 0) {
        body["fields"] = _formFields->toJson();
    }
    json["body"] = body;

    QJsonObject auth;
    auth["type"] = authTypeToString(_authType);
    auth["token"] = _authToken;
    auth["prefix"] = _authPrefix;
    auth["username"] = _authUsername;
    auth["password"] = _authPassword;
    json["auth"] = auth;

    return json;
}

void Request::fromJson(const QJsonObject &json)
{
    _hadId = json.contains("id");
    if (_hadId) {
        _id = json["id"].toString();
    }

    setName(json["name"].toString());
    setMethod(json["method"].toString("GET"));
    setUrl(json["url"].toString());
    _params->fromJson(json["params"].toArray());
    _headers->fromJson(json["headers"].toArray());

    QJsonObject body = json["body"].toObject();
    setBodyType(bodyTypeFromString(body["type"].toString()));
    setBodyText(body["text"].toString());
    setBodyFile(body["file"].toString());
    _formFields->fromJson(body["fields"].toArray());

    QJsonObject auth = json["auth"].toObject();
    setAuthType(authTypeFromString(auth["type"].toString()));
    setAuthToken(auth["token"].toString());
    setAuthPrefix(auth["prefix"].toString("Bearer"));
    setAuthUsername(auth["username"].toString());
    setAuthPassword(auth["password"].toString());
}

Node* Request::clone() const
{
    QJsonObject json = toJson();
    json.remove("id");

    Request *request = new Request();
    request->fromJson(json);

    return request;
}

QString Request::getId() const
{
    return _id;
}

bool Request::hadId() const
{
    return _hadId;
}

QString Request::getMethod() const
{
    return _method;
}

void Request::setMethod(QString method)
{
    method = method.trimmed().toUpper();
    if (method.isEmpty() || _method == method) {
        return;
    }

    _method = method;

    emit methodChanged();
    notifyChanged();
}

QString Request::getUrl() const
{
    return _url;
}

void Request::setUrl(QString url)
{
    if (_url == url) {
        return;
    }

    _url = url;

    emit urlChanged();
    notifyChanged();
}

KeyValueModel* Request::getParams() const
{
    return _params;
}

KeyValueModel* Request::getHeaders() const
{
    return _headers;
}

Request::BodyType Request::getBodyType() const
{
    return _bodyType;
}

void Request::setBodyType(BodyType bodyType)
{
    if (_bodyType == bodyType) {
        return;
    }

    _bodyType = bodyType;

    emit bodyTypeChanged();
    notifyChanged();
}

QString Request::getBodyText() const
{
    return _bodyText;
}

void Request::setBodyText(QString bodyText)
{
    if (_bodyText == bodyText) {
        return;
    }

    _bodyText = bodyText;

    emit bodyTextChanged();
    notifyChanged();
}

QString Request::getBodyFile() const
{
    return _bodyFile;
}

void Request::setBodyFile(QString bodyFile)
{
    if (_bodyFile == bodyFile) {
        return;
    }

    _bodyFile = bodyFile;

    emit bodyFileChanged();
    notifyChanged();
}

KeyValueModel* Request::getFormFields() const
{
    return _formFields;
}

Request::AuthType Request::getAuthType() const
{
    return _authType;
}

void Request::setAuthType(AuthType authType)
{
    if (_authType == authType) {
        return;
    }

    _authType = authType;

    emit authChanged();
    notifyChanged();
}

QString Request::getAuthToken() const
{
    return _authToken;
}

void Request::setAuthToken(QString authToken)
{
    if (_authToken == authToken) {
        return;
    }

    _authToken = authToken;

    emit authChanged();
    notifyChanged();
}

QString Request::getAuthPrefix() const
{
    return _authPrefix;
}

void Request::setAuthPrefix(QString authPrefix)
{
    if (_authPrefix == authPrefix) {
        return;
    }

    _authPrefix = authPrefix;

    emit authChanged();
    notifyChanged();
}

QString Request::getAuthUsername() const
{
    return _authUsername;
}

void Request::setAuthUsername(QString authUsername)
{
    if (_authUsername == authUsername) {
        return;
    }

    _authUsername = authUsername;

    emit authChanged();
    notifyChanged();
}

QString Request::getAuthPassword() const
{
    return _authPassword;
}

void Request::setAuthPassword(QString authPassword)
{
    if (_authPassword == authPassword) {
        return;
    }

    _authPassword = authPassword;

    emit authChanged();
    notifyChanged();
}

Response* Request::getResponse() const
{
    return _response;
}

void Request::setResponse(Response *response)
{
    Response *previous = _response;
    _response = response;

    emit responseChanged();

    if (previous != nullptr) {
        previous->deleteLater();
    }
}

bool Request::getBusy() const
{
    return _busy;
}

void Request::setBusy(bool busy)
{
    if (_busy == busy) {
        return;
    }

    _busy = busy;

    emit busyChanged();
}

QString Request::getDefaultContentType() const
{
    switch (_bodyType) {
    case JsonBody:
        return "application/json";
    case XmlBody:
        return "application/xml";
    case YamlBody:
        return "application/yaml";
    case TextBody:
        return "text/plain";
    case FormUrlEncodedBody:
        return "application/x-www-form-urlencoded";
    default:
        return QString();
    }
}

void Request::splitUrlQuery()
{
    int queryStart = _url.indexOf('?');
    if (queryStart < 0) {
        return;
    }

    QString query = _url.mid(queryStart + 1);
    int fragmentStart = query.indexOf('#');
    if (fragmentStart >= 0) {
        query.truncate(fragmentStart);
    }

    for (const QString &pair : query.split('&', Qt::SkipEmptyParts)) {
        int separator = pair.indexOf('=');
        QString key = separator < 0 ? pair : pair.left(separator);
        QString value = separator < 0 ? QString() : pair.mid(separator + 1);
        _params->append(QUrl::fromPercentEncoding(key.toUtf8()), QUrl::fromPercentEncoding(value.toUtf8()));
    }

    setUrl(_url.left(queryStart));
}

void Request::setBodyFileUrl(QUrl url)
{
    setBodyFile(url.toLocalFile());
}

QString Request::bodyTypeToString(BodyType bodyType)
{
    return BodyTypeNames.value(bodyType, "none");
}

Request::BodyType Request::bodyTypeFromString(QString bodyType)
{
    int index = BodyTypeNames.indexOf(bodyType);

    return index < 0 ? NoBody : static_cast<BodyType>(index);
}

QString Request::authTypeToString(AuthType authType)
{
    return AuthTypeNames.value(authType, "none");
}

Request::AuthType Request::authTypeFromString(QString authType)
{
    int index = AuthTypeNames.indexOf(authType);

    return index < 0 ? NoAuth : static_cast<AuthType>(index);
}
