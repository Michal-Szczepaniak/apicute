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

import QtQuick
import QtQuick.Controls
import apicute

Flickable {
    id: codeEditor

    property string text
    property alias readOnly: textArea.readOnly
    property alias textArea: textArea
    property bool wrap: false
    property string language

    signal edited(string text)

    function load() {
        if (textArea.text === text) return
        textArea.text = text
        highlighter.textDocument = textArea.textDocument
    }

    clip: true
    boundsBehavior: Flickable.StopAtBounds
    flickableDirection: wrap ? Flickable.VerticalFlick : Flickable.AutoFlickDirection

    onTextChanged: load()
    Component.onCompleted: load()

    ScrollBar.vertical: AppScrollBar {}

    ScrollBar.horizontal: AppScrollBar {
        policy: codeEditor.wrap ? ScrollBar.AlwaysOff : size < 1.0 ? ScrollBar.AlwaysOn : ScrollBar.AlwaysOff
    }

    TextArea.flickable: TextArea {
        id: textArea
        font: fixedFont
        wrapMode: codeEditor.wrap ? TextEdit.WrapAtWordBoundaryOrAnywhere : TextEdit.NoWrap
        selectByMouse: true
        persistentSelection: true
        tabStopDistance: fontMetrics.averageCharacterWidth * 4
        textFormat: TextEdit.PlainText
        onTextChanged: if (!readOnly && text !== codeEditor.text) codeEditor.edited(text)

        FontMetrics {
            id: fontMetrics
            font: fixedFont
        }
    }

    SyntaxHighlighter {
        id: highlighter
        viewportY: codeEditor.contentY - textArea.topPadding
        viewportHeight: codeEditor.height
        language: codeEditor.text.length > 16 * 1024 * 1024 ? "" : codeEditor.language
        dark: textArea.palette.base.hslLightness < 0.5
    }
}
