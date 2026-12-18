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

#ifndef RESPONSE_H
#define RESPONSE_H

#include <QObject>
#include <QNetworkReply>
#include <QUrl>
#include <QVariantList>

class Response : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int statusCode READ getStatusCode CONSTANT)
    Q_PROPERTY(QString reasonPhrase READ getReasonPhrase CONSTANT)
    Q_PROPERTY(QString error READ getError CONSTANT)
    Q_PROPERTY(qint64 elapsed READ getElapsed CONSTANT)
    Q_PROPERTY(qint64 size READ getSize CONSTANT)
    Q_PROPERTY(QString url READ getUrl CONSTANT)
    Q_PROPERTY(QString contentType READ getContentType CONSTANT)
    Q_PROPERTY(QString text READ getText CONSTANT)
    Q_PROPERTY(QString format READ getFormat CONSTANT)
    Q_PROPERTY(QString prettyText READ getPrettyText CONSTANT)
    Q_PROPERTY(bool binary READ isBinary CONSTANT)
    Q_PROPERTY(bool truncated READ isTruncated CONSTANT)
    Q_PROPERTY(QVariantList headers READ getHeaders CONSTANT)
    Q_PROPERTY(QVariantList cookies READ getCookies CONSTANT)
    Q_PROPERTY(QString note READ getNote NOTIFY noteChanged)
public:
    Response(QNetworkReply *reply, qint64 elapsed, QObject *parent = nullptr);
    Response(QString error, QObject *parent = nullptr);

    int getStatusCode() const;
    QString getReasonPhrase() const;
    QString getError() const;
    qint64 getElapsed() const;
    qint64 getSize() const;
    QString getUrl() const;
    QString getContentType() const;
    QString getText() const;
    QString getFormat() const;
    QString getPrettyText() const;
    bool isBinary() const;
    bool isTruncated() const;
    QVariantList getHeaders() const;
    QVariantList getCookies() const;
    QByteArray getBody() const;
    QString getNote() const;
    void setNote(QString note);
    QString getHeader(QString name) const;

    Q_INVOKABLE bool saveBody(QUrl url) const;

signals:
    void noteChanged();

private:
    void decodeBody();

private:
    int _statusCode;
    QString _reasonPhrase;
    QString _error;
    qint64 _elapsed;
    QString _url;
    QString _contentType;
    QByteArray _body;
    QString _text;
    QString _format;
    mutable QString _prettyText;
    bool _binary;
    bool _truncated;
    QVariantList _headers;
    QVariantList _cookies;
    QString _note;
};

#endif // RESPONSE_H
