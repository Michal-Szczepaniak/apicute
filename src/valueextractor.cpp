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


#include "valueextractor.h"
#include "structuredparser.h"

QString ValueExtractor::extract(Response *response, QString from, QString path, QString &error)
{
    error.clear();

    if (!response->getError().isEmpty()) {
        error = response->getError();
        return QString();
    }

    if (response->getStatusCode() < 200 || response->getStatusCode() >= 300) {
        error = QObject::tr("source request returned %1").arg(response->getStatusCode());
        return QString();
    }

    if (from == "header") {
        QString value = response->getHeader(path);
        if (value.isEmpty()) {
            error = QObject::tr("header %1 not found").arg(path);
        }
        return value;
    }

    if (from == "cookie") {
        for (const QVariant &cookie : response->getCookies()) {
            QVariantMap map = cookie.toMap();
            if (map["name"].toString() == path) {
                return map["value"].toString();
            }
        }

        error = QObject::tr("cookie %1 not found").arg(path);
        return QString();
    }

    if (path.trimmed().isEmpty()) {
        return response->getText().trimmed();
    }

    QString format = response->getFormat().isEmpty() ? QString("json") : response->getFormat();
    std::unique_ptr<StructuredItem> root = StructuredParser::parse(response->getText(), format, error);
    if (root == nullptr) {
        return QString();
    }

    const StructuredItem *item = root->find(path.trimmed());
    if (item == nullptr) {
        error = QObject::tr("%1 not found in response body").arg(path);
        return QString();
    }

    if (item->childCount() > 0) {
        error = QObject::tr("%1 is not a single value").arg(path);
        return QString();
    }

    return item->value;
}
