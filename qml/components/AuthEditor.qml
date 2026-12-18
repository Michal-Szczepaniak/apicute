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

ColumnLayout {
    id: authEditor

    property QtObject request: null
    readonly property int authType: request ? request.authType : Request.NoAuth

    spacing: 0

    SectionBar {
        Layout.fillWidth: true

        Label {
            text: qsTr("Type")
            opacity: 0.6
        }

        ComboBox {
            Layout.preferredWidth: 220
            textRole: "text"
            valueRole: "value"
            model: [
                { text: qsTr("No auth"), value: Request.NoAuth },
                { text: qsTr("Bearer token"), value: Request.BearerAuth },
                { text: qsTr("Basic auth"), value: Request.BasicAuth }
            ]
            currentIndex: authEditor.authType
            onActivated: authEditor.request.authType = currentValue
        }

        Item {
            Layout.fillWidth: true
        }
    }

    Label {
        Layout.fillWidth: true
        Layout.fillHeight: true
        visible: authEditor.authType === Request.NoAuth
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        opacity: 0.5
        text: qsTr("This request doesn't use authentication")
    }

    GridLayout {
        Layout.fillWidth: true
        Layout.margins: 12
        visible: authEditor.authType !== Request.NoAuth
        columns: 2
        columnSpacing: 12
        rowSpacing: 8

        Label {
            Layout.preferredWidth: 90
            visible: authEditor.authType === Request.BearerAuth
            text: qsTr("TOKEN")
            font.pointSize: Qt.application.font.pointSize * 0.85
            font.weight: Font.DemiBold
            opacity: 0.6
        }

        TextField {
            Layout.fillWidth: true
            visible: authEditor.authType === Request.BearerAuth
            font: fixedFont
            text: authEditor.request ? authEditor.request.authToken : ""
            placeholderText: "{{token}}"
            onTextEdited: authEditor.request.authToken = text
        }

        Label {
            Layout.preferredWidth: 90
            visible: authEditor.authType === Request.BearerAuth
            text: qsTr("PREFIX")
            font.pointSize: Qt.application.font.pointSize * 0.85
            font.weight: Font.DemiBold
            opacity: 0.6
        }

        TextField {
            Layout.fillWidth: true
            visible: authEditor.authType === Request.BearerAuth
            text: authEditor.request ? authEditor.request.authPrefix : ""
            placeholderText: "Bearer"
            onTextEdited: authEditor.request.authPrefix = text
        }

        Label {
            Layout.preferredWidth: 90
            visible: authEditor.authType === Request.BasicAuth
            text: qsTr("USERNAME")
            font.pointSize: Qt.application.font.pointSize * 0.85
            font.weight: Font.DemiBold
            opacity: 0.6
        }

        TextField {
            Layout.fillWidth: true
            visible: authEditor.authType === Request.BasicAuth
            text: authEditor.request ? authEditor.request.authUsername : ""
            onTextEdited: authEditor.request.authUsername = text
        }

        Label {
            Layout.preferredWidth: 90
            visible: authEditor.authType === Request.BasicAuth
            text: qsTr("PASSWORD")
            font.pointSize: Qt.application.font.pointSize * 0.85
            font.weight: Font.DemiBold
            opacity: 0.6
        }

        TextField {
            Layout.fillWidth: true
            visible: authEditor.authType === Request.BasicAuth
            text: authEditor.request ? authEditor.request.authPassword : ""
            echoMode: TextInput.PasswordEchoOnEdit
            onTextEdited: authEditor.request.authPassword = text
        }
    }

    Item {
        Layout.fillHeight: true
        visible: authEditor.authType !== Request.NoAuth
    }
}
