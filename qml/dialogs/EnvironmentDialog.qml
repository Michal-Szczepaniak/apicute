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
import "../components"

Dialog {
    id: environmentDialog

    property int selected: -1
    readonly property QtObject environment: selected < 0 ? workspace.baseEnvironment : workspace.environments[selected]

    title: qsTr("Environments")
    modal: true
    width: Overlay.overlay ? Overlay.overlay.width * 0.8 : 900
    height: Overlay.overlay ? Overlay.overlay.height * 0.8 : 600
    anchors.centerIn: Overlay.overlay
    standardButtons: Dialog.Close

    onOpened: selected = workspace.currentEnvironment

    Rectangle {
        anchors.fill: parent
        radius: 4
        color: "transparent"
        border.color: Qt.rgba(palette.text.r, palette.text.g, palette.text.b, 0.2)

        RowLayout {
            anchors.fill: parent
            anchors.margins: 1
            spacing: 0

            ColumnLayout {
                Layout.preferredWidth: 220
                Layout.fillHeight: true
                spacing: 0

                SectionBar {
                    Layout.fillWidth: true

                    Button {
                        text: qsTr("+ Add")
                        onClicked: {
                            workspace.addEnvironment(qsTr("New environment"))
                            environmentDialog.selected = workspace.environments.length - 1
                        }
                    }

                    Item {
                        Layout.fillWidth: true
                    }

                    Button {
                        text: qsTr("Remove")
                        enabled: environmentDialog.selected >= 0
                        onClicked: {
                            workspace.removeEnvironment(environmentDialog.selected)
                            environmentDialog.selected = -1
                        }
                    }
                }

                ListView {
                    id: environmentList
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    boundsBehavior: Flickable.StopAtBounds
                    model: [workspace.baseEnvironment].concat(workspace.environments)

                    ScrollBar.vertical: AppScrollBar {}

                    delegate: ItemDelegate {
                        id: environmentDelegate

                        readonly property bool current: index - 1 === environmentDialog.selected

                        width: ListView.view.width
                        height: 34
                        leftPadding: 14
                        text: modelData ? modelData.name : ""
                        font.weight: index === 0 ? Font.DemiBold : Font.Normal
                        onClicked: environmentDialog.selected = index - 1

                        contentItem: Label {
                            text: environmentDelegate.text
                            font: environmentDelegate.font
                            verticalAlignment: Text.AlignVCenter
                            elide: Text.ElideRight
                            color: palette.text
                        }

                        background: Rectangle {
                            color: environmentDelegate.current ? Qt.rgba(palette.highlight.r, palette.highlight.g, palette.highlight.b, 0.22)
                                 : environmentDelegate.hovered ? Qt.rgba(palette.text.r, palette.text.g, palette.text.b, 0.05) : "transparent"

                            Rectangle {
                                width: 3
                                height: parent.height
                                visible: environmentDelegate.current
                                color: palette.highlight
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

            Separator {
                Layout.fillHeight: true
            }

            ColumnLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: 0

                SectionBar {
                    Layout.fillWidth: true

                    Label {
                        text: qsTr("Name")
                        opacity: 0.6
                    }

                    TextField {
                        Layout.fillWidth: true
                        enabled: environmentDialog.selected >= 0
                        text: environmentDialog.environment ? environmentDialog.environment.name : ""
                        onTextEdited: environmentDialog.environment.name = text
                    }
                }

                Label {
                    Layout.fillWidth: true
                    Layout.margins: 12
                    Layout.bottomMargin: 4
                    wrapMode: Text.Wrap
                    opacity: 0.6
                    text: environmentDialog.selected < 0
                          ? qsTr("Base variables are always available. The selected environment and folder variables override them.")
                          : qsTr("Overrides base variables while this environment is selected.")
                }

                KeyValueEditor {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    model: environmentDialog.environment ? environmentDialog.environment.variables : null
                    allowSources: true
                    emptyText: qsTr("No variables")
                    onSourceRequested: (row, name) => sourceDialog.openFor(environmentDialog.environment, row, name)
                }
            }
        }
    }

    SourceDialog {
        id: sourceDialog
    }
}
