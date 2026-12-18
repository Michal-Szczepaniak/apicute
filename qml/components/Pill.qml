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

Label {
    id: pill

    property color tint: palette.text
    property bool solid: false

    leftPadding: 6
    rightPadding: 6
    topPadding: 2
    bottomPadding: 2
    font.pointSize: Qt.application.font.pointSize * 0.85
    font.weight: solid ? Font.Bold : Font.Normal
    color: solid ? "white" : tint

    background: Rectangle {
        radius: 3
        color: pill.solid ? pill.tint : Qt.rgba(pill.tint.r, pill.tint.g, pill.tint.b, 0.12)
        border.width: pill.solid ? 0 : 1
        border.color: Qt.rgba(pill.tint.r, pill.tint.g, pill.tint.b, 0.2)
    }
}
