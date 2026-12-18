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
import apicute

Item {
    id: requestEditor

    property QtObject request: null
    readonly property var preview: request ? (workspace.revision, httpClient.preview(request)) : null

    function send() {
        if (request === null) return
        request.splitUrlQuery()
        if (request.busy) {
            httpClient.cancel(request)
        } else {
            httpClient.send(request)
        }
    }

    onRequestChanged: if (request !== null) methodBox.editText = request.method

    MethodLabel {
        id: methodLabel
        visible: false
        method: requestEditor.request ? requestEditor.request.method : ""
    }

    Shortcut {
        sequences: ["Ctrl+Return", "Ctrl+Enter"]
        enabled: requestEditor.request !== null
        onActivated: requestEditor.send()
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 52
            color: "transparent"

            Rectangle {
                id: urlBar
                anchors.fill: parent
                anchors.margins: 8
                radius: 4
                color: palette.base
                border.color: urlField.activeFocus ? palette.highlight : Qt.rgba(palette.text.r, palette.text.g, palette.text.b, 0.2)

                RowLayout {
                    anchors.fill: parent
                    anchors.margins: 1
                    spacing: 0

                    ComboBox {
                        id: methodBox
                        Layout.preferredWidth: 110
                        Layout.fillHeight: true
                        editable: true
                        flat: true
                        font.bold: true
                        model: ["GET", "POST", "PUT", "PATCH", "DELETE", "HEAD", "OPTIONS"]
                        palette.text: methodLabel.color
                        onActivated: (index) => requestEditor.request.method = textAt(index)
                        onAccepted: requestEditor.request.method = editText
                        onActiveFocusChanged: if (!activeFocus && requestEditor.request !== null) {
                            requestEditor.request.method = editText
                            editText = requestEditor.request.method
                        }
                    }

                    Separator {
                        Layout.fillHeight: true
                    }

                    TextField {
                        id: urlField
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        font: fixedFont
                        leftPadding: 10
                        background: null
                        placeholderText: "https://{{host}}/path"
                        text: requestEditor.request ? requestEditor.request.url : ""
                        onTextEdited: requestEditor.request.url = text
                        onEditingFinished: if (requestEditor.request !== null) requestEditor.request.splitUrlQuery()
                        onAccepted: requestEditor.send()
                    }

                    Button {
                        Layout.fillHeight: true
                        flat: true
                        text: qsTr("cURL")
                        enabled: requestEditor.request !== null
                        ToolTip.visible: hovered && !copiedTip.visible
                        ToolTip.text: qsTr("Copy as cURL")
                        onClicked: copiedTip.show(httpClient.copyAsCurl(requestEditor.request), 3000)

                        ToolTip {
                            id: copiedTip
                        }
                    }

                    Button {
                        Layout.fillHeight: true
                        Layout.preferredWidth: 90
                        highlighted: true
                        text: requestEditor.request && requestEditor.request.busy ? qsTr("Cancel") : qsTr("Send")
                        onClicked: requestEditor.send()
                    }
                }
            }
        }

        Label {
            Layout.fillWidth: true
            Layout.leftMargin: 12
            Layout.rightMargin: 12
            Layout.bottomMargin: 6
            visible: requestEditor.preview !== null && requestEditor.request.url.indexOf("{{") >= 0
            elide: Text.ElideRight
            font: fixedFont
            opacity: 0.8
            color: requestEditor.preview && requestEditor.preview.unresolved.length > 0 ? "#e53e3e" : palette.text
            text: !requestEditor.preview ? "" : requestEditor.preview.unresolved.length > 0
                  ? qsTr("Unresolved: %1").arg(requestEditor.preview.unresolved.join(", "))
                  : "→ " + requestEditor.preview.url
        }

        Separator {
            Layout.fillWidth: true
        }

        AppTabBar {
            id: tabs
            Layout.fillWidth: true

            AppTabButton {
                text: qsTr("Params")
                badge: requestEditor.request && requestEditor.request.params.count > 0 ? requestEditor.request.params.count : ""
            }

            AppTabButton {
                text: qsTr("Headers")
                badge: requestEditor.request && requestEditor.request.headers.count > 0 ? requestEditor.request.headers.count : ""
            }

            AppTabButton {
                text: qsTr("Body")
                badge: !requestEditor.request ? "" : ["", "JSON", "XML", "YAML", qsTr("Text"), qsTr("Form"), qsTr("Multipart"), qsTr("File")][requestEditor.request.bodyType]
            }

            AppTabButton {
                text: qsTr("Auth")
                badge: !requestEditor.request ? "" : ["", qsTr("Bearer"), qsTr("Basic")][requestEditor.request.authType]
            }
        }

        StackLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            currentIndex: tabs.currentIndex

            KeyValueEditor {
                model: requestEditor.request ? requestEditor.request.params : null
                emptyText: qsTr("No query parameters")
            }

            KeyValueEditor {
                model: requestEditor.request ? requestEditor.request.headers : null
                keyPlaceholder: qsTr("header")
                emptyText: qsTr("No headers")
            }

            BodyEditor {
                request: requestEditor.request
            }

            AuthEditor {
                request: requestEditor.request
            }
        }
    }
}
