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
import QtQuick.Dialogs
import QtQuick.Layouts

ColumnLayout {
    id: keyValueEditor

    property alias model: listView.model
    property bool allowFiles: false
    property bool allowSources: false
    property string keyPlaceholder: qsTr("name")
    property string valuePlaceholder: qsTr("value")
    property string emptyText: qsTr("Nothing here yet")

    signal sourceRequested(int row, string name)

    spacing: 0

    SectionBar {
        Layout.fillWidth: true

        Button {
            text: qsTr("+ Add")
            enabled: listView.model !== null
            onClicked: {
                listView.model.append("", "")
                listView.positionViewAtEnd()
            }
        }

        Item {
            Layout.fillWidth: true
        }

        Label {
            visible: listView.count > 0
            opacity: 0.6
            text: qsTr("%n item(s)", "", listView.count)
        }
    }

    Rectangle {
        Layout.fillWidth: true
        Layout.fillHeight: true
        Layout.margins: 8
        radius: 4
        color: "transparent"
        border.color: Qt.rgba(palette.text.r, palette.text.g, palette.text.b, 0.2)

        ListView {
            id: listView
            anchors.fill: parent
            anchors.margins: 1
            clip: true
            boundsBehavior: Flickable.StopAtBounds

            ScrollBar.vertical: AppScrollBar {}

            Label {
                anchors.centerIn: parent
                visible: listView.count === 0
                opacity: 0.5
                text: keyValueEditor.emptyText
            }

            header: Rectangle {
                width: listView.width
                height: listView.count > 0 ? 30 : 0
                visible: listView.count > 0
                color: Qt.rgba(palette.text.r, palette.text.g, palette.text.b, 0.04)

                RowLayout {
                    anchors.fill: parent
                    spacing: 0

                    Item {
                        Layout.preferredWidth: 40
                    }

                    Label {
                        Layout.fillWidth: true
                        Layout.preferredWidth: 1
                        leftPadding: 8
                        text: qsTr("NAME")
                        font.pointSize: Qt.application.font.pointSize * 0.85
                        font.weight: Font.DemiBold
                        opacity: 0.6
                    }

                    Label {
                        Layout.fillWidth: true
                        Layout.preferredWidth: 2
                        leftPadding: 8
                        text: qsTr("VALUE")
                        font.pointSize: Qt.application.font.pointSize * 0.85
                        font.weight: Font.DemiBold
                        opacity: 0.6
                    }
                }

                Separator {
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.bottom: parent.bottom
                }
            }

            delegate: Rectangle {
                id: row

                required property var model
                required property int index

                width: listView.width
                height: 36
                color: rowHover.hovered ? Qt.rgba(palette.text.r, palette.text.g, palette.text.b, 0.03) : "transparent"

                HoverHandler {
                    id: rowHover
                }

                RowLayout {
                    anchors.fill: parent
                    anchors.bottomMargin: 1
                    spacing: 0

                    CheckBox {
                        Layout.preferredWidth: 40
                        Layout.fillHeight: true
                        checked: row.model.active
                        onToggled: row.model.active = checked
                        ToolTip.visible: hovered
                        ToolTip.text: checked ? qsTr("Enabled") : qsTr("Disabled")
                    }

                    Separator {
                        Layout.fillHeight: true
                    }

                    TextField {
                        Layout.fillWidth: true
                        Layout.preferredWidth: 1
                        Layout.fillHeight: true
                        background: Rectangle {
                            color: parent.activeFocus ? Qt.rgba(palette.highlight.r, palette.highlight.g, palette.highlight.b, 0.12) : "transparent"
                        }
                        opacity: row.model.active ? 1.0 : 0.5
                        text: row.model.key
                        placeholderText: keyValueEditor.keyPlaceholder
                        onTextEdited: row.model.key = text
                    }

                    Separator {
                        Layout.fillHeight: true
                    }

                    TextField {
                        Layout.fillWidth: true
                        Layout.preferredWidth: 2
                        Layout.fillHeight: true
                        visible: !row.model.isFile
                        background: Rectangle {
                            color: parent.activeFocus ? Qt.rgba(palette.highlight.r, palette.highlight.g, palette.highlight.b, 0.12) : "transparent"
                        }
                        opacity: row.model.active ? 1.0 : 0.5
                        text: row.model.value
                        placeholderText: keyValueEditor.valuePlaceholder
                        onTextEdited: row.model.value = text
                    }

                    Button {
                        Layout.fillWidth: true
                        Layout.preferredWidth: 2
                        Layout.margins: 3
                        visible: row.model.isFile
                        text: row.model.value === "" ? qsTr("Choose file…") : row.model.value.split("/").pop()
                        onClicked: {
                            fileDialog.row = row.index
                            fileDialog.open()
                        }
                    }

                    ComboBox {
                        Layout.margins: 3
                        visible: keyValueEditor.allowFiles
                        model: [qsTr("Text"), qsTr("File")]
                        currentIndex: row.model.isFile ? 1 : 0
                        onActivated: (choice) => keyValueEditor.model.setIsFile(row.index, choice === 1)
                    }

                    Button {
                        Layout.margins: 3
                        visible: keyValueEditor.allowSources
                        text: row.model.hasSource ? qsTr("Source ✓") : qsTr("Source")
                        highlighted: row.model.hasSource
                        onClicked: keyValueEditor.sourceRequested(row.index, row.model.key)
                    }

                    ToolButton {
                        Layout.fillHeight: true
                        text: "✕"
                        opacity: rowHover.hovered ? 1.0 : 0.4
                        onClicked: keyValueEditor.model.remove(row.index)
                        ToolTip.visible: hovered
                        ToolTip.text: qsTr("Remove")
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

    FileDialog {
        id: fileDialog

        property int row: -1

        onAccepted: keyValueEditor.model.setFileValue(row, selectedFile)
    }
}
