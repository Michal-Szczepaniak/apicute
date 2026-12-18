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


#include "syntaxhighlighter.h"
#include <QAbstractTextDocumentLayout>
#include <QHash>
#include <QTextBlock>
#include <QTextDocument>

static const qreal Overscan = 600;

SyntaxHighlighter::SyntaxHighlighter(QObject *parent) :
    QObject(parent),
    _textDocument(nullptr),
    _document(nullptr),
    _dark(false),
    _viewportY(0),
    _viewportHeight(0),
    _generation(0),
    _applying(false)
{
    _timer.setSingleShot(true);
    _timer.setInterval(0);
    connect(&_timer, &QTimer::timeout, this, &SyntaxHighlighter::highlightViewport);
}

QQuickTextDocument* SyntaxHighlighter::getTextDocument() const
{
    return _textDocument;
}

void SyntaxHighlighter::setTextDocument(QQuickTextDocument *textDocument)
{
    if (_textDocument == textDocument) {
        return;
    }

    if (_document != nullptr) {
        disconnect(_document, nullptr, this, nullptr);
    }

    _textDocument = textDocument;
    _document = _textDocument == nullptr ? nullptr : _textDocument->textDocument();

    if (_document != nullptr) {
        connect(_document, &QTextDocument::contentsChange, this, &SyntaxHighlighter::onContentsChange);
    }

    invalidate();

    emit textDocumentChanged();
}

QString SyntaxHighlighter::getLanguage() const
{
    return _language;
}

void SyntaxHighlighter::setLanguage(QString language)
{
    if (_language == language) {
        return;
    }

    _language = language;
    updateRules();
    invalidate();

    emit languageChanged();
}

bool SyntaxHighlighter::getDark() const
{
    return _dark;
}

void SyntaxHighlighter::setDark(bool dark)
{
    if (_dark == dark) {
        return;
    }

    _dark = dark;
    invalidate();

    emit darkChanged();
}

qreal SyntaxHighlighter::getViewportY() const
{
    return _viewportY;
}

void SyntaxHighlighter::setViewportY(qreal viewportY)
{
    if (_viewportY == viewportY) {
        return;
    }

    _viewportY = viewportY;
    _timer.start();

    emit viewportChanged();
}

qreal SyntaxHighlighter::getViewportHeight() const
{
    return _viewportHeight;
}

void SyntaxHighlighter::setViewportHeight(qreal viewportHeight)
{
    if (_viewportHeight == viewportHeight) {
        return;
    }

    _viewportHeight = viewportHeight;
    _timer.start();

    emit viewportChanged();
}

void SyntaxHighlighter::onContentsChange(int position, int charsRemoved, int charsAdded)
{
    Q_UNUSED(charsRemoved)

    if (_applying) {
        return;
    }

    QTextBlock end = _document->findBlock(position + charsAdded);
    for (QTextBlock block = _document->findBlock(position); block.isValid(); block = block.next()) {
        block.setUserState(-1);
        if (block == end) {
            break;
        }
    }

    _timer.start();
}

void SyntaxHighlighter::highlightViewport()
{
    if (_document == nullptr || _document->isEmpty()) {
        return;
    }

    QAbstractTextDocumentLayout *layout = _document->documentLayout();
    int start = layout->hitTest(QPointF(0, qMax<qreal>(0, _viewportY - Overscan)), Qt::FuzzyHit);
    qreal bottom = _viewportY + _viewportHeight + Overscan;

    int first = -1;
    int last = -1;
    for (QTextBlock block = _document->findBlock(qMax(0, start)); block.isValid(); block = block.next()) {
        if (layout->blockBoundingRect(block).top() > bottom) {
            break;
        }

        if (block.userState() == _generation) {
            continue;
        }

        block.setUserState(_generation);
        block.layout()->setFormats(highlightLine(block.text()));

        if (first < 0) {
            first = block.position();
        }
        last = block.position() + block.length();
    }

    if (first >= 0) {
        _applying = true;
        _document->markContentsDirty(first, qMin(last, _document->characterCount()) - first);
        _applying = false;
    }
}

void SyntaxHighlighter::updateRules()
{
    _rules.clear();

    if (_language == "json") {
        _rules.append({QRegularExpression("-?\\b\\d+(\\.\\d+)?([eE][-+]?\\d+)?\\b"), NumberStyle, 0});
        _rules.append({QRegularExpression("\\b(true|false|null)\\b"), LiteralStyle, 0});
        _rules.append({QRegularExpression("\"(?:[^\"\\\\]|\\\\.)*\""), StringStyle, 0});
        _rules.append({QRegularExpression("(\"(?:[^\"\\\\]|\\\\.)*\")\\s*:"), KeyStyle, 1});
    } else if (_language == "xml") {
        _rules.append({QRegularExpression("</?|/?>|<\\?|\\?>"), PunctuationStyle, 0});
        _rules.append({QRegularExpression("</?\\??([\\w:.-]+)"), TagStyle, 1});
        _rules.append({QRegularExpression("\\s([\\w:.-]+)\\s*="), AttributeStyle, 1});
        _rules.append({QRegularExpression("\"[^\"]*\"|'[^']*'"), StringStyle, 0});
        _rules.append({QRegularExpression("&#?\\w+;"), LiteralStyle, 0});
        _rules.append({QRegularExpression("<!--.*?-->"), CommentStyle, 0});
    } else if (_language == "yaml") {
        _rules.append({QRegularExpression("(?:^|:\\s+|-\\s+)(true|false|null|~|[-+]?\\d+(?:\\.\\d+)?)\\s*(?:#.*)?$"), NumberStyle, 1});
        _rules.append({QRegularExpression("\"(?:[^\"\\\\]|\\\\.)*\"|'[^']*'"), StringStyle, 0});
        _rules.append({QRegularExpression("^\\s*(?:-\\s+)?([^\\s#'\"][^#]*?|\"[^\"]*\"|'[^']*')\\s*:(?=\\s|$)"), KeyStyle, 1});
        _rules.append({QRegularExpression("[&*][\\w-]+|^(?:---|\\.\\.\\.)"), LiteralStyle, 0});
        _rules.append({QRegularExpression("(?:^|\\s)(#.*)$"), CommentStyle, 1});
    }
}

void SyntaxHighlighter::invalidate()
{
    _generation++;
    _timer.start();
}

QList<QTextLayout::FormatRange> SyntaxHighlighter::highlightLine(const QString &text) const
{
    QList<QTextLayout::FormatRange> ranges;
    if (_rules.isEmpty() || text.isEmpty()) {
        return ranges;
    }

    QVector<int> styles(text.size(), -1);
    for (const Rule &rule : _rules) {
        QRegularExpressionMatchIterator iterator = rule.pattern.globalMatch(text);
        while (iterator.hasNext()) {
            QRegularExpressionMatch match = iterator.next();
            qsizetype end = match.capturedEnd(rule.group);
            for (qsizetype i = match.capturedStart(rule.group); i >= 0 && i < end; i++) {
                styles[i] = rule.style;
            }
        }
    }

    for (qsizetype i = 0; i < styles.size();) {
        qsizetype start = i;
        while (i < styles.size() && styles[i] == styles[start]) {
            i++;
        }

        if (styles[start] >= 0) {
            ranges.append({static_cast<int>(start), static_cast<int>(i - start), getFormat(styles[start])});
        }
    }

    return ranges;
}

QTextCharFormat SyntaxHighlighter::getFormat(int style) const
{
    static const QHash<int, QPair<QColor, QColor>> colors = {
        {KeyStyle, {QColor("#0451a5"), QColor("#9cdcfe")}},
        {StringStyle, {QColor("#a31515"), QColor("#ce9178")}},
        {NumberStyle, {QColor("#098658"), QColor("#b5cea8")}},
        {LiteralStyle, {QColor("#0000ff"), QColor("#569cd6")}},
        {CommentStyle, {QColor("#008000"), QColor("#6a9955")}},
        {TagStyle, {QColor("#800000"), QColor("#569cd6")}},
        {AttributeStyle, {QColor("#e50000"), QColor("#9cdcfe")}},
        {PunctuationStyle, {QColor("#800000"), QColor("#808080")}}
    };

    QTextCharFormat format;
    format.setForeground(_dark ? colors[style].second : colors[style].first);
    if (style == CommentStyle) {
        format.setFontItalic(true);
    }

    return format;
}
