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

#ifndef FORMATTER_H
#define FORMATTER_H

#include <QObject>

class Formatter : public QObject
{
    Q_OBJECT
public:
    explicit Formatter(QObject *parent = nullptr);

    Q_INVOKABLE QString prettify(QString text, QString format) const;

    static QString detectFormat(QString contentType, const QString &text);
    static QString prettyJson(const QString &text);
    static QString prettyXml(const QString &text);
};

#endif // FORMATTER_H
