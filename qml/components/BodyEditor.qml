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
import apicute

ColumnLayout {
    id: bodyEditor

    property QtObject request: null

    spacing: 0

    readonly property string language: {
        if (!request) return ""
        switch (request.bodyType) {
        case Request.JsonBody: return "json"
        case Request.XmlBody: return "xml"
        case Request.YamlBody: return "yaml"
        default: return ""
        }
    }

    SectionBar {
        Layout.fillWidth: true

        Label {
            text: qsTr("Type")
            opacity: 0.6
        }

        ComboBox {
            id: typeBox
            Layout.preferredWidth: 220
            textRole: "text"
            valueRole: "value"
            model: [
                { text: qsTr("No body"), value: Request.NoBody },
                { text: "JSON", value: Request.JsonBody },
                { text: "XML", value: Request.XmlBody },
                { text: "YAML", value: Request.YamlBody },
                { text: qsTr("Plain text"), value: Request.TextBody },
                { text: qsTr("Form URL encoded"), value: Request.FormUrlEncodedBody },
                { text: qsTr("Multipart form"), value: Request.MultipartBody },
                { text: qsTr("File"), value: Request.FileBody }
            ]
            currentIndex: bodyEditor.request ? bodyEditor.request.bodyType : 0
            onActivated: bodyEditor.request.bodyType = currentValue
        }

        Item {
            Layout.fillWidth: true
        }

        Button {
            visible: bodyEditor.language === "json" || bodyEditor.language === "xml"
            text: qsTr("Beautify")
            onClicked: bodyEditor.request.bodyText = formatter.prettify(bodyEditor.request.bodyText, bodyEditor.language)
        }
    }

    StackLayout {
        Layout.fillWidth: true
        Layout.fillHeight: true
        currentIndex: {
            if (!bodyEditor.request) return 0
            switch (bodyEditor.request.bodyType) {
            case Request.NoBody: return 0
            case Request.FormUrlEncodedBody: return 2
            case Request.MultipartBody: return 3
            case Request.FileBody: return 4
            default: return 1
            }
        }

        Label {
            text: qsTr("This request has no body")
            opacity: 0.5
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
        }

        CodeEditor {
            id: textEditor
            language: bodyEditor.language
            text: bodyEditor.request ? bodyEditor.request.bodyText : ""
            onEdited: (text) => { if (bodyEditor.request) bodyEditor.request.bodyText = text }
        }

        KeyValueEditor {
            model: bodyEditor.request ? bodyEditor.request.formFields : null
            emptyText: qsTr("No form fields")
        }

        KeyValueEditor {
            model: bodyEditor.request ? bodyEditor.request.formFields : null
            allowFiles: true
            emptyText: qsTr("No form fields")
        }

        ColumnLayout {
            spacing: 8

            RowLayout {
                Layout.fillWidth: true
                Layout.margins: 12
                spacing: 8

                TextField {
                    Layout.fillWidth: true
                    readOnly: true
                    placeholderText: qsTr("No file selected")
                    text: bodyEditor.request ? bodyEditor.request.bodyFile : ""
                }

                Button {
                    text: qsTr("Choose file…")
                    onClicked: bodyFileDialog.open()
                }
            }

            Item {
                Layout.fillHeight: true
            }
        }
    }

    FileDialog {
        id: bodyFileDialog
        onAccepted: bodyEditor.request.setBodyFileUrl(selectedFile)
    }
}
