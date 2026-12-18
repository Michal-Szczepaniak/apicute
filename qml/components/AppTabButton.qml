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

TabButton {
    id: tabButton

    property string badge

    width: implicitWidth
    implicitHeight: 40
    leftPadding: 14
    rightPadding: 14

    contentItem: Row {
        spacing: 6

        Label {
            anchors.verticalCenter: parent.verticalCenter
            text: tabButton.text
            font.weight: tabButton.checked ? Font.DemiBold : Font.Normal
            opacity: tabButton.checked ? 1.0 : tabButton.hovered ? 0.85 : 0.6
        }

        Pill {
            anchors.verticalCenter: parent.verticalCenter
            visible: tabButton.badge !== ""
            text: tabButton.badge
        }
    }

    background: Rectangle {
        color: tabButton.hovered && !tabButton.checked ? Qt.rgba(palette.text.r, palette.text.g, palette.text.b, 0.04) : "transparent"

        Rectangle {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            height: 2
            visible: tabButton.checked
            color: palette.highlight
        }
    }
}
