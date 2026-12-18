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

#ifndef STRUCTUREDPARSER_H
#define STRUCTUREDPARSER_H

#include <QString>
#include "structureditem.h"

namespace YAML {
class Node;
}

class StructuredParser
{
public:
    static std::unique_ptr<StructuredItem> parse(const QString &text, QString format, QString &error);

private:
    StructuredParser(const QString &text);

    std::unique_ptr<StructuredItem> parseJson(QString &error);
    bool parseJsonValue(StructuredItem *item);
    bool parseJsonString(QString &result);
    bool parseJsonLiteral(QString literal);
    void skipWhitespace();

    static std::unique_ptr<StructuredItem> parseXml(const QString &text, QString &error);
    static std::unique_ptr<StructuredItem> parseYaml(const QString &text, QString &error);
    static void convertYaml(const YAML::Node &node, StructuredItem *item);

private:
    const QString &_text;
    qsizetype _position;
    QString _error;
};

#endif // STRUCTUREDPARSER_H
