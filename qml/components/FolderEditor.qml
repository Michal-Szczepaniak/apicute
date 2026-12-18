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
    id: folderEditor

    property QtObject folder: null

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        ColumnLayout {
            Layout.fillWidth: true
            Layout.preferredHeight: 52
            Layout.leftMargin: 12
            Layout.rightMargin: 12
            spacing: 0

            Label {
                Layout.fillWidth: true
                Layout.alignment: Qt.AlignVCenter
                text: folderEditor.folder ? folderEditor.folder.name : ""
                font.bold: true
                font.pointSize: Qt.application.font.pointSize * 1.2
                elide: Text.ElideRight
            }
        }

        Separator {
            Layout.fillWidth: true
        }

        AppTabBar {
            Layout.fillWidth: true

            AppTabButton {
                text: qsTr("Variables")
                badge: folderEditor.folder && folderEditor.folder.variables.count > 0 ? folderEditor.folder.variables.count : ""
            }
        }

        Label {
            Layout.fillWidth: true
            Layout.margins: 12
            wrapMode: Text.Wrap
            opacity: 0.6
            text: qsTr("Folder variables are available to every request inside this folder and override environment variables.")
        }

        KeyValueEditor {
            Layout.fillWidth: true
            Layout.fillHeight: true
            model: folderEditor.folder ? folderEditor.folder.variables : null
            emptyText: qsTr("No folder variables")
        }
    }
}
