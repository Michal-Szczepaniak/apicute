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

#ifndef REQUEST_H
#define REQUEST_H

#include <QUrl>
#include "node.h"
#include "keyvaluemodel.h"
#include "response.h"

class Request : public Node
{
    Q_OBJECT
    Q_PROPERTY(QString id READ getId CONSTANT)
    Q_PROPERTY(QString method READ getMethod WRITE setMethod NOTIFY methodChanged)
    Q_PROPERTY(QString url READ getUrl WRITE setUrl NOTIFY urlChanged)
    Q_PROPERTY(KeyValueModel* params READ getParams CONSTANT)
    Q_PROPERTY(KeyValueModel* headers READ getHeaders CONSTANT)
    Q_PROPERTY(BodyType bodyType READ getBodyType WRITE setBodyType NOTIFY bodyTypeChanged)
    Q_PROPERTY(QString bodyText READ getBodyText WRITE setBodyText NOTIFY bodyTextChanged)
    Q_PROPERTY(QString bodyFile READ getBodyFile WRITE setBodyFile NOTIFY bodyFileChanged)
    Q_PROPERTY(KeyValueModel* formFields READ getFormFields CONSTANT)
    Q_PROPERTY(AuthType authType READ getAuthType WRITE setAuthType NOTIFY authChanged)
    Q_PROPERTY(QString authToken READ getAuthToken WRITE setAuthToken NOTIFY authChanged)
    Q_PROPERTY(QString authPrefix READ getAuthPrefix WRITE setAuthPrefix NOTIFY authChanged)
    Q_PROPERTY(QString authUsername READ getAuthUsername WRITE setAuthUsername NOTIFY authChanged)
    Q_PROPERTY(QString authPassword READ getAuthPassword WRITE setAuthPassword NOTIFY authChanged)
    Q_PROPERTY(Response* response READ getResponse NOTIFY responseChanged)
    Q_PROPERTY(bool busy READ getBusy NOTIFY busyChanged)
public:
    enum BodyType {
        NoBody,
        JsonBody,
        XmlBody,
        YamlBody,
        TextBody,
        FormUrlEncodedBody,
        MultipartBody,
        FileBody
    };
    Q_ENUM(BodyType)

    enum AuthType {
        NoAuth,
        BearerAuth,
        BasicAuth
    };
    Q_ENUM(AuthType)

    explicit Request(QObject *parent = nullptr);

    bool isFolder() const override;
    QJsonObject toJson() const override;
    void fromJson(const QJsonObject &json) override;
    Node* clone() const override;

    QString getId() const;
    bool hadId() const;
    QString getMethod() const;
    void setMethod(QString method);
    QString getUrl() const;
    void setUrl(QString url);
    KeyValueModel* getParams() const;
    KeyValueModel* getHeaders() const;
    BodyType getBodyType() const;
    void setBodyType(BodyType bodyType);
    QString getBodyText() const;
    void setBodyText(QString bodyText);
    QString getBodyFile() const;
    void setBodyFile(QString bodyFile);
    KeyValueModel* getFormFields() const;
    AuthType getAuthType() const;
    void setAuthType(AuthType authType);
    QString getAuthToken() const;
    void setAuthToken(QString authToken);
    QString getAuthPrefix() const;
    void setAuthPrefix(QString authPrefix);
    QString getAuthUsername() const;
    void setAuthUsername(QString authUsername);
    QString getAuthPassword() const;
    void setAuthPassword(QString authPassword);
    Response* getResponse() const;
    void setResponse(Response *response);
    bool getBusy() const;
    void setBusy(bool busy);
    QString getDefaultContentType() const;

    Q_INVOKABLE void splitUrlQuery();
    Q_INVOKABLE void setBodyFileUrl(QUrl url);

    static QString bodyTypeToString(BodyType bodyType);
    static BodyType bodyTypeFromString(QString bodyType);
    static QString authTypeToString(AuthType authType);
    static AuthType authTypeFromString(QString authType);

signals:
    void methodChanged();
    void urlChanged();
    void bodyTypeChanged();
    void bodyTextChanged();
    void bodyFileChanged();
    void authChanged();
    void responseChanged();
    void busyChanged();

private:
    QString _id;
    bool _hadId;
    QString _method;
    QString _url;
    KeyValueModel *_params;
    KeyValueModel *_headers;
    BodyType _bodyType;
    QString _bodyText;
    QString _bodyFile;
    KeyValueModel *_formFields;
    AuthType _authType;
    QString _authToken;
    QString _authPrefix;
    QString _authUsername;
    QString _authPassword;
    Response *_response;
    bool _busy;
};

#endif // REQUEST_H
