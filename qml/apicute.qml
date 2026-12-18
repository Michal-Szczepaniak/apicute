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

import QtCore
import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import "components"

ApplicationWindow {
    id: window

    property QtObject currentNode: null
    readonly property bool requestSelected: currentNode !== null && !currentNode.isFolder

    width: 1400
    height: 900
    visible: true
    title: workspace.name + " — apicute"

    Settings {
        id: settings

        property alias x: window.x
        property alias y: window.y
        property alias width: window.width
        property alias height: window.height
        property bool stacked: false
        property var mainSplitState
        property var requestSplitState
    }

    function restoreLastRequest() {
        var request = workspace.findRequest(workspace.getState("lastRequest") || "")
        currentNode = null
        if (request !== null) sidebar.reveal(request)
    }

    onCurrentNodeChanged: if (requestSelected) workspace.setState("lastRequest", currentNode.id)

    Connections {
        target: workspace

        function onPathChanged() {
            window.restoreLastRequest()
        }
    }

    Component.onCompleted: {
        restoreLastRequest()
        if (settings.mainSplitState) mainSplit.restoreState(settings.mainSplitState)
        if (settings.requestSplitState) requestSplit.restoreState(settings.requestSplitState)
    }

    Component.onDestruction: {
        settings.mainSplitState = mainSplit.saveState()
        settings.requestSplitState = requestSplit.saveState()
    }

    menuBar: MenuBar {
        Menu {
            title: qsTr("&File")

            Action {
                text: qsTr("New &request")
                shortcut: "Ctrl+N"
                onTriggered: sidebar.newRequest(window.currentNode)
            }

            Action {
                text: qsTr("New &folder")
                shortcut: "Ctrl+Shift+N"
                onTriggered: sidebar.newFolder(window.currentNode)
            }

            MenuSeparator {}

            Action {
                text: qsTr("&Open workspace…")
                shortcut: "Ctrl+O"
                onTriggered: workspaceDialog.open()
            }

            Action {
                text: qsTr("&Import from Insomnia…")
                onTriggered: importDialog.open()
            }

            Action {
                text: qsTr("&Environments…")
                shortcut: "Ctrl+E"
                onTriggered: sidebar.editEnvironments()
            }

            MenuSeparator {}

            Action {
                text: qsTr("&Quit")
                shortcut: StandardKey.Quit
                onTriggered: Qt.quit()
            }
        }

        Menu {
            title: qsTr("&View")

            Action {
                text: qsTr("Response below request")
                checkable: true
                checked: settings.stacked
                onTriggered: settings.stacked = checked
            }
        }
    }

    FolderDialog {
        id: workspaceDialog
        title: qsTr("Open workspace")
        currentFolder: "file://" + workspace.path
        onAccepted: workspace.openUrl(selectedFolder)
    }

    FileDialog {
        id: importDialog
        title: qsTr("Import from Insomnia")
        nameFilters: [qsTr("Insomnia export (*.yaml *.yml *.json)"), qsTr("All files (*)")]
        onAccepted: {
            importResultDialog.text = treeModel.importInsomnia(selectedFile)
            importResultDialog.open()
        }
    }

    Dialog {
        id: importResultDialog

        property alias text: importResultLabel.text

        title: qsTr("Import")
        modal: true
        width: Math.min(560, window.width - 40)
        anchors.centerIn: Overlay.overlay
        standardButtons: Dialog.Ok

        Label {
            id: importResultLabel
            width: parent.width
            wrapMode: Text.Wrap
        }
    }

    SplitView {
        id: mainSplit
        anchors.fill: parent
        orientation: Qt.Horizontal
        handle: AppSplitHandle {}

        Sidebar {
            id: sidebar
            SplitView.preferredWidth: 300
            SplitView.minimumWidth: 160
            currentNode: window.currentNode
            onNodeSelected: (node) => window.currentNode = node
        }

        Item {
            SplitView.fillWidth: true

            Label {
                anchors.centerIn: parent
                visible: window.currentNode === null
                text: qsTr("Select or create a request")
                opacity: 0.6
            }

            FolderEditor {
                anchors.fill: parent
                visible: window.currentNode !== null && window.currentNode.isFolder
                folder: visible ? window.currentNode : null
            }

            SplitView {
                id: requestSplit
                anchors.fill: parent
                visible: window.requestSelected
                orientation: settings.stacked ? Qt.Vertical : Qt.Horizontal
                handle: AppSplitHandle {}

                RequestEditor {
                    SplitView.preferredWidth: requestSplit.width / 2
                    SplitView.preferredHeight: requestSplit.height / 2
                    SplitView.minimumWidth: 300
                    SplitView.minimumHeight: 150
                    request: window.requestSelected ? window.currentNode : null
                }

                ResponseView {
                    SplitView.fillWidth: true
                    SplitView.fillHeight: true
                    request: window.requestSelected ? window.currentNode : null
                }
            }
        }
    }
}
