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

Rectangle {
    id: segmentedControl

    property var model: []
    property int currentIndex: 0

    signal activated(int index)

    implicitWidth: row.implicitWidth + 2
    implicitHeight: 28
    radius: 4
    color: "transparent"
    border.color: Qt.rgba(palette.text.r, palette.text.g, palette.text.b, 0.2)

    Row {
        id: row
        anchors.fill: parent
        anchors.margins: 1

        Repeater {
            model: segmentedControl.model

            delegate: AbstractButton {
                id: segment

                required property string modelData
                required property int index
                readonly property bool current: index === segmentedControl.currentIndex

                height: row.height
                leftPadding: 12
                rightPadding: 12
                hoverEnabled: true
                onClicked: segmentedControl.activated(index)

                contentItem: Label {
                    text: segment.modelData
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    font.weight: segment.current ? Font.DemiBold : Font.Normal
                    color: segment.current ? palette.highlightedText : palette.text
                    opacity: segment.current || segment.hovered ? 1.0 : 0.7
                }

                background: Rectangle {
                    radius: 3
                    color: segment.current ? palette.highlight : segment.hovered ? Qt.rgba(palette.text.r, palette.text.g, palette.text.b, 0.06) : "transparent"
                }
            }
        }
    }
}
