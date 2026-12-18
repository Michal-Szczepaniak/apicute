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
    id: methodLabel

    property string method
    property bool pill: false

    text: method === "DELETE" ? "DEL" : method === "OPTIONS" ? "OPT" : method
    horizontalAlignment: Text.AlignHCenter
    font.bold: true
    font.pointSize: Qt.application.font.pointSize * (pill ? 0.7 : 0.8)
    topPadding: pill ? 1 : 0
    bottomPadding: pill ? 1 : 0
    color: {
        switch (method) {
        case "GET": return "#8d6cde"
        case "POST": return "#38a169"
        case "PUT": return "#dd6b20"
        case "PATCH": return "#d69e2e"
        case "DELETE": return "#e53e3e"
        case "HEAD":
        case "OPTIONS": return "#3182ce"
        default: return palette.text
        }
    }

    background: Rectangle {
        visible: methodLabel.pill
        radius: 3
        color: Qt.rgba(methodLabel.color.r, methodLabel.color.g, methodLabel.color.b, 0.15)
        border.color: Qt.rgba(methodLabel.color.r, methodLabel.color.g, methodLabel.color.b, 0.35)
    }
}
