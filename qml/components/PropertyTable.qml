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
import QtQuick.Layouts

Item {
    id: propertyTable

    property alias model: listView.model
    property string emptyText
    property bool showDetails: false
    readonly property real nameWidth: Math.max(120, frame.width * 0.3)

    Rectangle {
        id: frame
        anchors.fill: parent
        anchors.margins: 8
        radius: 4
        color: "transparent"
        border.color: Qt.rgba(palette.text.r, palette.text.g, palette.text.b, 0.2)
    }

    ColumnLayout {
        anchors.fill: frame
        anchors.margins: 1
        spacing: 0

        SectionBar {
            Layout.fillWidth: true
            implicitHeight: 30
            color: Qt.rgba(palette.text.r, palette.text.g, palette.text.b, 0.04)
            visible: listView.count > 0

            Label {
                Layout.preferredWidth: propertyTable.nameWidth - 8
                text: qsTr("NAME")
                font.pointSize: Qt.application.font.pointSize * 0.85
                font.weight: Font.DemiBold
                opacity: 0.6
            }

            Label {
                Layout.fillWidth: true
                text: qsTr("VALUE")
                font.pointSize: Qt.application.font.pointSize * 0.85
                font.weight: Font.DemiBold
                opacity: 0.6
            }
        }

        ListView {
            id: listView
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            boundsBehavior: Flickable.StopAtBounds

            ScrollBar.vertical: AppScrollBar {}

            Label {
                anchors.centerIn: parent
                visible: listView.count === 0
                opacity: 0.5
                text: propertyTable.emptyText
            }

            delegate: Rectangle {
                required property var modelData
                required property int index

                width: listView.width
                implicitHeight: content.implicitHeight + 1
                color: index % 2 === 1 ? Qt.rgba(palette.text.r, palette.text.g, palette.text.b, 0.025) : "transparent"

                ColumnLayout {
                    id: content
                    width: parent.width
                    spacing: 0

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 0

                        TextArea {
                            Layout.preferredWidth: propertyTable.nameWidth
                            Layout.alignment: Qt.AlignTop
                            readOnly: true
                            selectByMouse: true
                            wrapMode: TextEdit.WrapAnywhere
                            font.weight: Font.DemiBold
                            background: null
                            text: modelData.name
                        }

                        TextArea {
                            Layout.fillWidth: true
                            readOnly: true
                            selectByMouse: true
                            wrapMode: TextEdit.WrapAnywhere
                            font: fixedFont
                            background: null
                            text: modelData.value
                        }
                    }

                    Label {
                        Layout.leftMargin: propertyTable.nameWidth + 6
                        Layout.bottomMargin: 6
                        visible: propertyTable.showDetails
                        opacity: 0.6
                        text: !propertyTable.showDetails ? "" : [modelData.domain, modelData.path, modelData.expires, modelData.httpOnly ? "HttpOnly" : "", modelData.secure ? "Secure" : ""].filter((part) => part !== undefined && part !== "").join(" · ")
                    }
                }

                Separator {
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.bottom: parent.bottom
                }
            }
        }
    }
}
