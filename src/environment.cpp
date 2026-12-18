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

#include "environment.h"
#include <QQmlEngine>

Environment::Environment(QObject *parent) :
    QObject(parent),
    _variables(new KeyValueModel(this))
{
    QQmlEngine::setObjectOwnership(this, QQmlEngine::CppOwnership);
    connect(_variables, &KeyValueModel::modified, this, &Environment::modified);
}

QString Environment::getName() const
{
    return _name;
}

void Environment::setName(QString name)
{
    if (_name == name) {
        return;
    }

    _name = name;

    emit nameChanged();
    emit modified();
}

KeyValueModel* Environment::getVariables() const
{
    return _variables;
}

QJsonObject Environment::toJson() const
{
    QJsonObject json;
    json["name"] = _name;
    json["variables"] = _variables->toJson();

    return json;
}

void Environment::fromJson(const QJsonObject &json)
{
    setName(json["name"].toString());
    _variables->fromJson(json["variables"].toArray());
}
