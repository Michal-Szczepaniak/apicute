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

#ifndef ENVIRONMENT_H
#define ENVIRONMENT_H

#include <QObject>
#include <QJsonObject>
#include "keyvaluemodel.h"

class Environment : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString name READ getName WRITE setName NOTIFY nameChanged)
    Q_PROPERTY(KeyValueModel* variables READ getVariables CONSTANT)
public:
    explicit Environment(QObject *parent = nullptr);

    QString getName() const;
    void setName(QString name);
    KeyValueModel* getVariables() const;
    QJsonObject toJson() const;
    void fromJson(const QJsonObject &json);

signals:
    void nameChanged();
    void modified();

private:
    QString _name;
    KeyValueModel *_variables;
};

#endif // ENVIRONMENT_H
