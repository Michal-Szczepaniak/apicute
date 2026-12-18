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

#include "structuredparser.h"
#include <QObject>
#include <QRegularExpression>
#include <QXmlStreamReader>
#include <yaml-cpp/yaml.h>

static const int MaxDepth = 512;

std::unique_ptr<StructuredItem> StructuredParser::parse(const QString &text, QString format, QString &error)
{
    error.clear();

    if (format == "json") {
        StructuredParser parser(text);
        return parser.parseJson(error);
    }

    if (format == "xml") {
        return parseXml(text, error);
    }

    if (format == "yaml") {
        return parseYaml(text, error);
    }

    error = QObject::tr("Unsupported format");

    return nullptr;
}

StructuredParser::StructuredParser(const QString &text) :
    _text(text),
    _position(0)
{
}

std::unique_ptr<StructuredItem> StructuredParser::parseJson(QString &error)
{
    std::unique_ptr<StructuredItem> root = std::make_unique<StructuredItem>();
    if (!parseJsonValue(root.get())) {
        error = QObject::tr("Invalid JSON at position %1: %2").arg(_position).arg(_error);
        return nullptr;
    }

    skipWhitespace();
    if (_position < _text.size()) {
        error = QObject::tr("Invalid JSON at position %1: unexpected data after the end").arg(_position);
        return nullptr;
    }

    return root;
}

bool StructuredParser::parseJsonValue(StructuredItem *item)
{
    int depth = 0;
    for (StructuredItem *parent = item->parent; parent != nullptr; parent = parent->parent) {
        depth++;
    }
    if (depth > MaxDepth) {
        _error = QObject::tr("nesting too deep");
        return false;
    }

    skipWhitespace();
    if (_position >= _text.size()) {
        _error = QObject::tr("unexpected end");
        return false;
    }

    QChar c = _text[_position];
    if (c == '{') {
        item->type = StructuredItem::Object;
        _position++;
        skipWhitespace();
        if (_position < _text.size() && _text[_position] == '}') {
            _position++;
            return true;
        }

        while (true) {
            skipWhitespace();
            QString key;
            if (!parseJsonString(key)) {
                return false;
            }

            skipWhitespace();
            if (_position >= _text.size() || _text[_position] != ':') {
                _error = QObject::tr("expected ':'");
                return false;
            }
            _position++;

            if (!parseJsonValue(item->addChild(key, StructuredItem::Null))) {
                return false;
            }

            skipWhitespace();
            if (_position < _text.size() && _text[_position] == ',') {
                _position++;
                continue;
            }
            if (_position < _text.size() && _text[_position] == '}') {
                _position++;
                return true;
            }

            _error = QObject::tr("expected ',' or '}'");
            return false;
        }
    }

    if (c == '[') {
        item->type = StructuredItem::Array;
        _position++;
        skipWhitespace();
        if (_position < _text.size() && _text[_position] == ']') {
            _position++;
            return true;
        }

        while (true) {
            if (!parseJsonValue(item->addChild(QString::number(item->childCount()), StructuredItem::Null))) {
                return false;
            }

            skipWhitespace();
            if (_position < _text.size() && _text[_position] == ',') {
                _position++;
                continue;
            }
            if (_position < _text.size() && _text[_position] == ']') {
                _position++;
                return true;
            }

            _error = QObject::tr("expected ',' or ']'");
            return false;
        }
    }

    if (c == '"') {
        item->type = StructuredItem::String;
        return parseJsonString(item->value);
    }

    if (c == 't' || c == 'f') {
        item->type = StructuredItem::Bool;
        item->value = c == 't' ? "true" : "false";
        return parseJsonLiteral(item->value);
    }

    if (c == 'n') {
        item->type = StructuredItem::Null;
        item->value = "null";
        return parseJsonLiteral(item->value);
    }

    qsizetype start = _position;
    while (_position < _text.size() && (_text[_position].isDigit() || QStringLiteral("+-.eE").contains(_text[_position]))) {
        _position++;
    }

    if (start == _position) {
        _error = QObject::tr("unexpected character '%1'").arg(c);
        return false;
    }

    item->type = StructuredItem::Number;
    item->value = _text.mid(start, _position - start);

    return true;
}

bool StructuredParser::parseJsonString(QString &result)
{
    if (_position >= _text.size() || _text[_position] != '"') {
        _error = QObject::tr("expected string");
        return false;
    }
    _position++;

    result.clear();
    while (_position < _text.size()) {
        QChar c = _text[_position++];
        if (c == '"') {
            return true;
        }

        if (c != '\\') {
            result += c;
            continue;
        }

        if (_position >= _text.size()) {
            break;
        }

        QChar escaped = _text[_position++];
        switch (escaped.unicode()) {
        case 'n':
            result += '\n';
            break;
        case 't':
            result += '\t';
            break;
        case 'r':
            result += '\r';
            break;
        case 'b':
            result += '\b';
            break;
        case 'f':
            result += '\f';
            break;
        case 'u': {
            bool ok = false;
            ushort code = _text.mid(_position, 4).toUShort(&ok, 16);
            if (!ok) {
                _error = QObject::tr("invalid unicode escape");
                return false;
            }

            result += QChar(code);
            _position += 4;
            break;
        }
        default:
            result += escaped;
        }
    }

    _error = QObject::tr("unterminated string");

    return false;
}

bool StructuredParser::parseJsonLiteral(QString literal)
{
    if (QStringView(_text).mid(_position, literal.size()) != literal) {
        _error = QObject::tr("invalid literal");
        return false;
    }

    _position += literal.size();

    return true;
}

void StructuredParser::skipWhitespace()
{
    while (_position < _text.size() && _text[_position].isSpace()) {
        _position++;
    }
}

std::unique_ptr<StructuredItem> StructuredParser::parseXml(const QString &text, QString &error)
{
    std::unique_ptr<StructuredItem> root = std::make_unique<StructuredItem>(QString(), StructuredItem::Element);
    StructuredItem *current = root.get();

    QXmlStreamReader reader(text);
    while (!reader.atEnd()) {
        switch (reader.readNext()) {
        case QXmlStreamReader::StartElement: {
            current = current->addChild(reader.qualifiedName().toString(), StructuredItem::Element);
            for (const QXmlStreamAttribute &attribute : reader.attributes()) {
                current->addChild("@" + attribute.qualifiedName().toString(), StructuredItem::Attribute)->value = attribute.value().toString();
            }
            break;
        }
        case QXmlStreamReader::EndElement:
            if (current->childCount() == 1 && current->children[0]->type == StructuredItem::Text) {
                current->value = current->children[0]->value;
                current->children.clear();
            }
            current = current->parent == nullptr ? current : current->parent;
            break;
        case QXmlStreamReader::Characters:
            if (!reader.isWhitespace()) {
                current->addChild("#text", StructuredItem::Text)->value = reader.text().toString().trimmed();
            }
            break;
        default:
            break;
        }
    }

    if (reader.hasError()) {
        error = QObject::tr("Invalid XML at line %1: %2").arg(reader.lineNumber()).arg(reader.errorString());
        return nullptr;
    }

    return root;
}

std::unique_ptr<StructuredItem> StructuredParser::parseYaml(const QString &text, QString &error)
{
    try {
        std::vector<YAML::Node> documents = YAML::LoadAll(text.toStdString());
        std::unique_ptr<StructuredItem> root = std::make_unique<StructuredItem>();
        if (documents.size() == 1) {
            convertYaml(documents[0], root.get());
            return root;
        }

        root->type = StructuredItem::Array;
        for (const YAML::Node &document : documents) {
            convertYaml(document, root->addChild(QString::number(root->childCount()), StructuredItem::Null));
        }

        return root;
    } catch (const YAML::Exception &exception) {
        error = QObject::tr("Invalid YAML: %1").arg(QString::fromStdString(exception.what()));
    }

    return nullptr;
}

void StructuredParser::convertYaml(const YAML::Node &node, StructuredItem *item)
{
    static const QRegularExpression numberPattern("^[-+]?(\\d+\\.?\\d*([eE][-+]?\\d+)?|\\.inf|\\.nan|0x[0-9a-fA-F]+)$");
    static const QStringList boolValues = {"true", "false", "True", "False", "TRUE", "FALSE"};
    static const QStringList nullValues = {"null", "Null", "NULL", "~"};

    switch (node.Type()) {
    case YAML::NodeType::Map:
        item->type = StructuredItem::Object;
        for (YAML::const_iterator iterator = node.begin(); iterator != node.end(); ++iterator) {
            QString key = iterator->first.IsScalar() ? QString::fromStdString(iterator->first.Scalar()) : QStringLiteral("?");
            convertYaml(iterator->second, item->addChild(key, StructuredItem::Null));
        }
        break;
    case YAML::NodeType::Sequence:
        item->type = StructuredItem::Array;
        for (YAML::const_iterator iterator = node.begin(); iterator != node.end(); ++iterator) {
            convertYaml(*iterator, item->addChild(QString::number(item->childCount()), StructuredItem::Null));
        }
        break;
    case YAML::NodeType::Scalar:
        item->value = QString::fromStdString(node.Scalar());
        if (node.Tag() == "!") {
            item->type = StructuredItem::String;
        } else if (boolValues.contains(item->value)) {
            item->type = StructuredItem::Bool;
        } else if (nullValues.contains(item->value)) {
            item->type = StructuredItem::Null;
        } else if (numberPattern.match(item->value).hasMatch()) {
            item->type = StructuredItem::Number;
        } else {
            item->type = StructuredItem::String;
        }
        break;
    case YAML::NodeType::Null:
    case YAML::NodeType::Undefined:
        item->type = StructuredItem::Null;
        item->value = "null";
        break;
    }
}
