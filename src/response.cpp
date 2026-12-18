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

#include "response.h"
#include <QFile>
#include <QNetworkCookie>
#include <QRegularExpression>
#include <QStringDecoder>
#include "formatter.h"

static const qint64 MaxTextSize = 4 * 1024 * 1024;
static const QStringList BinaryTypes = {"image/", "audio/", "video/", "font/", "application/octet-stream", "application/pdf", "application/zip", "application/gzip"};

Response::Response(QNetworkReply *reply, qint64 elapsed, QObject *parent) :
    QObject(parent),
    _statusCode(reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt()),
    _reasonPhrase(reply->attribute(QNetworkRequest::HttpReasonPhraseAttribute).toString()),
    _elapsed(elapsed),
    _url(reply->url().toString()),
    _contentType(reply->header(QNetworkRequest::ContentTypeHeader).toString()),
    _body(reply->readAll()),
    _binary(false),
    _truncated(false)
{
    if (_statusCode == 0 && reply->error() != QNetworkReply::NoError) {
        _error = reply->errorString();
    }

    for (const QNetworkReply::RawHeaderPair &header : reply->rawHeaderPairs()) {
        _headers.append(QVariantMap{{"name", QString::fromLatin1(header.first)}, {"value", QString::fromUtf8(header.second)}});
    }

    const QList<QNetworkCookie> cookies = reply->header(QNetworkRequest::SetCookieHeader).value<QList<QNetworkCookie>>();
    for (const QNetworkCookie &cookie : cookies) {
        _cookies.append(QVariantMap{
            {"name", QString::fromUtf8(cookie.name())},
            {"value", QString::fromUtf8(cookie.value())},
            {"domain", cookie.domain()},
            {"path", cookie.path()},
            {"expires", cookie.isSessionCookie() ? tr("Session") : cookie.expirationDate().toString(Qt::ISODate)},
            {"httpOnly", cookie.isHttpOnly()},
            {"secure", cookie.isSecure()}
        });
    }

    decodeBody();
}

Response::Response(QString error, QObject *parent) :
    QObject(parent),
    _statusCode(0),
    _error(error),
    _elapsed(0),
    _binary(false),
    _truncated(false)
{
}

int Response::getStatusCode() const
{
    return _statusCode;
}

QString Response::getReasonPhrase() const
{
    return _reasonPhrase;
}

QString Response::getError() const
{
    return _error;
}

qint64 Response::getElapsed() const
{
    return _elapsed;
}

qint64 Response::getSize() const
{
    return _body.size();
}

QString Response::getUrl() const
{
    return _url;
}

QString Response::getContentType() const
{
    return _contentType;
}

QString Response::getText() const
{
    return _text;
}

QString Response::getFormat() const
{
    return _format;
}

QString Response::getPrettyText() const
{
    if (_prettyText.isEmpty() && !_text.isEmpty()) {
        _prettyText = Formatter().prettify(_text, _format);
    }

    return _prettyText;
}

bool Response::isBinary() const
{
    return _binary;
}

bool Response::isTruncated() const
{
    return _truncated;
}

QVariantList Response::getHeaders() const
{
    return _headers;
}

QVariantList Response::getCookies() const
{
    return _cookies;
}

QByteArray Response::getBody() const
{
    return _body;
}

QString Response::getNote() const
{
    return _note;
}

void Response::setNote(QString note)
{
    _note = note;

    emit noteChanged();
}

QString Response::getHeader(QString name) const
{
    for (const QVariant &header : _headers) {
        QVariantMap map = header.toMap();
        if (map["name"].toString().compare(name, Qt::CaseInsensitive) == 0) {
            return map["value"].toString();
        }
    }

    return QString();
}

bool Response::saveBody(QUrl url) const
{
    QFile file(url.toLocalFile());
    if (!file.open(QIODevice::WriteOnly)) {
        return false;
    }

    return file.write(_body) == _body.size();
}

void Response::decodeBody()
{
    for (const QString &type : BinaryTypes) {
        if (_contentType.startsWith(type, Qt::CaseInsensitive)) {
            _binary = true;
            return;
        }
    }

    if (_body.left(1024).contains('\0')) {
        _binary = true;
        return;
    }

    _truncated = _body.size() > MaxTextSize;

    QRegularExpressionMatch match = QRegularExpression("charset=\"?([^;\"\\s]+)", QRegularExpression::CaseInsensitiveOption).match(_contentType);
    QStringDecoder decoder(match.hasMatch() ? match.captured(1).toUtf8().constData() : "UTF-8");
    if (!decoder.isValid()) {
        decoder = QStringDecoder(QStringDecoder::Utf8);
    }

    _text = decoder.decode(_body.left(MaxTextSize));
    _format = _truncated ? QString() : Formatter::detectFormat(_contentType, _text);
}
