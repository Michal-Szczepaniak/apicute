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

Dialog {
    id: sourceDialog

    property QtObject environment: null
    property int row: -1
    property string name
    property string status

    function openFor(targetEnvironment, targetRow, targetName) {
        environment = targetEnvironment
        row = targetRow
        name = targetName
        status = ""

        var source = environment.variables.getSource(row)
        var requests = [{ id: "", name: qsTr("None") }].concat(workspace.requestList())
        requestBox.model = requests
        requestBox.currentIndex = Math.max(0, requests.findIndex((request) => request.id === source.request))
        fromBox.currentIndex = Math.max(0, ["body", "header", "cookie"].indexOf(source.from))
        pathField.text = source.path
        statusesField.text = source.statuses
        whenEmptyBox.checked = source.whenEmpty
        open()
    }

    function apply() {
        environment.variables.setSource(row, {
            request: requestBox.currentValue,
            from: fromBox.currentValue,
            path: pathField.text.trim(),
            statuses: statusesField.text.trim(),
            whenEmpty: whenEmptyBox.checked
        })
    }

    title: qsTr("Source of \"%1\"").arg(name)
    modal: true
    width: 560
    anchors.centerIn: Overlay.overlay
    standardButtons: Dialog.Ok | Dialog.Cancel

    onAccepted: apply()

    Connections {
        target: httpClient

        function onRefreshFinished(refreshedName, ok, message) {
            if (refreshedName === sourceDialog.name) {
                sourceDialog.status = ok ? qsTr("Refreshed") : qsTr("Failed: %1").arg(message)
            }
        }
    }

    GridLayout {
        width: parent.width
        columns: 2
        columnSpacing: 12

        Label {
            Layout.columnSpan: 2
            Layout.fillWidth: true
            wrapMode: Text.Wrap
            opacity: 0.7
            text: qsTr("The value is taken from the response of a request. It's refreshed when a request using this variable gets one of the statuses below, and then that request is sent again once.")
        }

        Label {
            text: qsTr("Request")
        }

        ComboBox {
            id: requestBox
            Layout.fillWidth: true
            textRole: "name"
            valueRole: "id"
        }

        Label {
            text: qsTr("Take from")
        }

        ComboBox {
            id: fromBox
            Layout.fillWidth: true
            textRole: "text"
            valueRole: "value"
            model: [
                { text: qsTr("Body"), value: "body" },
                { text: qsTr("Header"), value: "header" },
                { text: qsTr("Cookie"), value: "cookie" }
            ]
        }

        Label {
            text: fromBox.currentValue === "body" ? qsTr("Path") : qsTr("Name")
        }

        TextField {
            id: pathField
            Layout.fillWidth: true
            font: fixedFont
            placeholderText: fromBox.currentValue === "body" ? qsTr("access_token, data.token, items[0].id (empty = whole body)")
                             : fromBox.currentValue === "header" ? "X-Auth-Token" : "session"
        }

        Label {
            text: qsTr("Refresh on")
        }

        TextField {
            id: statusesField
            Layout.fillWidth: true
            placeholderText: "401, 403"
        }

        Item {
            implicitWidth: 1
        }

        CheckBox {
            id: whenEmptyBox
            text: qsTr("Refresh before sending when empty")
        }

        Item {
            implicitWidth: 1
        }

        RowLayout {
            Button {
                text: qsTr("Refresh now")
                enabled: requestBox.currentValue !== ""
                onClicked: {
                    sourceDialog.apply()
                    sourceDialog.status = qsTr("Refreshing…")
                    httpClient.refreshVariable(sourceDialog.environment, sourceDialog.name)
                }
            }

            Label {
                Layout.fillWidth: true
                elide: Text.ElideRight
                text: sourceDialog.status
            }
        }
    }
}
