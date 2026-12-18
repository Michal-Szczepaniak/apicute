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

#include "formatter.h"
#include <QXmlStreamReader>
#include <QXmlStreamWriter>

static int hexValue(const QString &text, qsizetype position)
{
    bool ok = false;
    int value = text.mid(position, 4).toInt(&ok, 16);

    return ok && position + 4 <= text.size() ? value : -1;
}

static qsizetype decodeUnicodeEscape(const QString &text, qsizetype position, QString &result)
{
    int code = hexValue(text, position + 2);
    if (code < 0) {
        return 0;
    }

    if (QChar::isHighSurrogate(code)) {
        int low = text.mid(position + 6, 2) == QLatin1String("\\u") ? hexValue(text, position + 8) : -1;
        if (low < 0 || !QChar::isLowSurrogate(low)) {
            return 0;
        }

        result += QChar(code);
        result += QChar(low);
        return 12;
    }

    if (QChar::isSurrogate(code) || !QChar(code).isPrint() || code == '"' || code == '\\') {
        return 0;
    }

    result += QChar(code);

    return 6;
}

Formatter::Formatter(QObject *parent) : QObject(parent)
{
}

QString Formatter::prettify(QString text, QString format) const
{
    if (format == "json") {
        return prettyJson(text);
    }

    if (format == "xml") {
        return prettyXml(text);
    }

    return text;
}

QString Formatter::detectFormat(QString contentType, const QString &text)
{
    contentType = contentType.toLower();
    if (contentType.contains("html")) {
        return QString();
    }
    if (contentType.contains("json")) {
        return "json";
    }
    if (contentType.contains("xml")) {
        return "xml";
    }
    if (contentType.contains("yaml") || contentType.contains("yml")) {
        return "yaml";
    }

    QStringView start = QStringView(text).left(256).trimmed();
    if (start.startsWith('{') || start.startsWith('[')) {
        return "json";
    }
    if (start.startsWith(QLatin1String("<?xml"))) {
        return "xml";
    }

    return QString();
}

QString Formatter::prettyJson(const QString &text)
{
    QString result;
    result.reserve(text.size() * 2);

    int indent = 0;
    bool inString = false;
    auto newline = [&]() {
        result += '\n';
        result += QString(indent * 2, ' ');
    };

    for (qsizetype i = 0; i < text.size(); i++) {
        QChar c = text[i];
        if (inString) {
            if (c != '\\' || i + 1 >= text.size()) {
                result += c;
                inString = c != '"';
                continue;
            }

            if (text[i + 1] == '/') {
                result += '/';
                i++;
                continue;
            }

            qsizetype consumed = text[i + 1] == 'u' ? decodeUnicodeEscape(text, i, result) : 0;
            if (consumed > 0) {
                i += consumed - 1;
                continue;
            }

            result += c;
            result += text[++i];
            continue;
        }

        switch (c.unicode()) {
        case '"':
            inString = true;
            result += c;
            break;
        case '{':
        case '[': {
            result += c;
            qsizetype next = i + 1;
            while (next < text.size() && text[next].isSpace()) {
                next++;
            }

            if (next < text.size() && (text[next] == '}' || text[next] == ']')) {
                result += text[next];
                i = next;
                break;
            }

            indent++;
            newline();
            break;
        }
        case '}':
        case ']':
            indent = qMax(0, indent - 1);
            newline();
            result += c;
            break;
        case ',':
            result += c;
            newline();
            break;
        case ':':
            result += ": ";
            break;
        default:
            if (!c.isSpace()) {
                result += c;
            }
        }
    }

    return result;
}

QString Formatter::prettyXml(const QString &text)
{
    QString result;
    QXmlStreamReader reader(text);
    QXmlStreamWriter writer(&result);
    writer.setAutoFormatting(true);
    writer.setAutoFormattingIndent(2);

    while (!reader.atEnd()) {
        reader.readNext();
        if (reader.isCharacters() && reader.isWhitespace()) {
            continue;
        }

        writer.writeCurrentToken(reader);
    }

    return reader.hasError() ? text : result;
}
