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

#ifndef SYNTAXHIGHLIGHTER_H
#define SYNTAXHIGHLIGHTER_H

#include <QObject>
#include <QQuickTextDocument>
#include <QRegularExpression>
#include <QTextCharFormat>
#include <QTextLayout>
#include <QTimer>
#include <QVector>

class SyntaxHighlighter : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QQuickTextDocument* textDocument READ getTextDocument WRITE setTextDocument NOTIFY textDocumentChanged)
    Q_PROPERTY(QString language READ getLanguage WRITE setLanguage NOTIFY languageChanged)
    Q_PROPERTY(bool dark READ getDark WRITE setDark NOTIFY darkChanged)
    Q_PROPERTY(qreal viewportY READ getViewportY WRITE setViewportY NOTIFY viewportChanged)
    Q_PROPERTY(qreal viewportHeight READ getViewportHeight WRITE setViewportHeight NOTIFY viewportChanged)
public:
    explicit SyntaxHighlighter(QObject *parent = nullptr);

    QQuickTextDocument* getTextDocument() const;
    void setTextDocument(QQuickTextDocument *textDocument);
    QString getLanguage() const;
    void setLanguage(QString language);
    bool getDark() const;
    void setDark(bool dark);
    qreal getViewportY() const;
    void setViewportY(qreal viewportY);
    qreal getViewportHeight() const;
    void setViewportHeight(qreal viewportHeight);

signals:
    void textDocumentChanged();
    void languageChanged();
    void darkChanged();
    void viewportChanged();

private slots:
    void onContentsChange(int position, int charsRemoved, int charsAdded);
    void highlightViewport();

private:
    enum Style {
        KeyStyle,
        StringStyle,
        NumberStyle,
        LiteralStyle,
        CommentStyle,
        TagStyle,
        AttributeStyle,
        PunctuationStyle
    };

    struct Rule {
        QRegularExpression pattern;
        Style style;
        int group;
    };

    void updateRules();
    void invalidate();
    QList<QTextLayout::FormatRange> highlightLine(const QString &text) const;
    QTextCharFormat getFormat(int style) const;

private:
    QQuickTextDocument *_textDocument;
    QTextDocument *_document;
    QString _language;
    bool _dark;
    qreal _viewportY;
    qreal _viewportHeight;
    int _generation;
    bool _applying;
    QVector<Rule> _rules;
    QTimer _timer;
};

#endif // SYNTAXHIGHLIGHTER_H
