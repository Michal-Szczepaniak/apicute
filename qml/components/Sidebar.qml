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
import "../dialogs"

Item {
    id: sidebar

    property QtObject currentNode: null
    property QtObject dragNode: null
    property bool restorePending: true
    property bool scrollRestored: false
    property point dragPosition
    property int dropRow: -1

    signal nodeSelected(QtObject node)

    function nodeAtPosition(scenePosition) {
        var cell = treeView.cellAtPosition(treeView.contentItem.mapFromItem(null, scenePosition), true)
        return cell.y >= 0 ? treeModel.nodeAt(treeView.index(cell.y, 0)) : null
    }

    function requestRestore() {
        scrollRestored = false
        restorePending = true
        Qt.callLater(tryRestore)
    }

    function tryRestore() {
        if (!restorePending || treeView.rows === 0) return
        restorePending = false
        restoreExpanded()
    }

    function restoreExpanded() {
        scrollRestored = false
        for (var index of treeModel.expandedIndexes()) {
            var row = treeView.rowAtIndex(index)
            if (row >= 0 && !treeView.isExpanded(row)) treeView.expand(row)
        }
        scrollRestoreTimer.restart()
    }

    function restoreScroll() {
        var maxY = Math.max(0, treeView.contentHeight - treeView.height)
        treeView.contentY = Math.min(maxY, Number(workspace.getState("treeScroll") || 0))
        scrollRestored = true
    }

    function editEnvironments() {
        environmentDialog.open()
    }

    function reveal(node) {
        treeView.expandToIndex(treeModel.indexOf(node))
        nodeSelected(node)
    }

    function newRequest(at) {
        var request = treeModel.createRequest(at)
        reveal(request)
        renameDialog.openFor(request)
    }

    function newFolder(at) {
        var folder = treeModel.createFolder(at)
        reveal(folder)
        renameDialog.openFor(folder)
    }

    function updateDrop(scenePosition) {
        dragPosition = sidebar.mapFromItem(null, scenePosition)
        dropRow = treeView.cellAtPosition(treeView.contentItem.mapFromItem(null, scenePosition), true).y
    }

    function finishDrop() {
        var target = dropRow >= 0 ? treeModel.nodeAt(treeView.index(dropRow, 0)) : null
        if (target !== dragNode) treeModel.move(dragNode, target)
        dragNode = null
        dropRow = -1
    }

    Component.onCompleted: requestRestore()

    Component.onDestruction: if (scrollRestored) workspace.setState("treeScroll", treeView.contentY)

    Timer {
        id: scrollRestoreTimer
        interval: 50
        onTriggered: sidebar.restoreScroll()
    }

    Timer {
        id: scrollSaveTimer
        interval: 300
        onTriggered: workspace.setState("treeScroll", treeView.contentY)
    }

    Connections {
        target: treeModel

        function onModelReset() {
            sidebar.requestRestore()
        }
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        SectionBar {
            Layout.fillWidth: true
            Layout.preferredHeight: 52

            Label {
                Layout.fillWidth: true
                Layout.leftMargin: 4
                text: workspace.name
                font.bold: true
                font.pointSize: Qt.application.font.pointSize * 1.1
                elide: Text.ElideRight
            }

            Button {
                text: qsTr("+ New")
                onClicked: addMenu.popup()

                Menu {
                    id: addMenu

                    MenuItem {
                        text: qsTr("New request")
                        onTriggered: sidebar.newRequest(sidebar.currentNode)
                    }

                    MenuItem {
                        text: qsTr("New folder")
                        onTriggered: sidebar.newFolder(sidebar.currentNode)
                    }
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.margins: 8
            spacing: 6

            ComboBox {
                Layout.fillWidth: true
                textRole: "name"
                model: [{ name: qsTr("No environment") }].concat(workspace.environments)
                currentIndex: workspace.currentEnvironment + 1
                onActivated: (index) => workspace.currentEnvironment = index - 1
            }

            Button {
                text: "⚙"
                onClicked: environmentDialog.open()
                ToolTip.visible: hovered
                ToolTip.text: qsTr("Edit environments")
            }
        }

        Separator {
            Layout.fillWidth: true
        }

        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true

            TreeView {
                id: treeView
                anchors.fill: parent
                clip: true
                interactive: false
                model: treeModel

                onRowsChanged: sidebar.tryRestore()
                onContentYChanged: if (sidebar.scrollRestored) scrollSaveTimer.restart()

                onExpanded: (row, depth) => workspace.setExpanded(treeModel.nodeAt(treeView.index(row, 0)), true)
                onCollapsed: (row, recursively) => workspace.setExpanded(treeModel.nodeAt(treeView.index(row, 0)), false)

                ScrollBar.vertical: AppScrollBar {}

                delegate: TreeViewDelegate {
                    id: delegate

                    required property string name
                    required property bool isFolder
                    required property string method
                    required property QtObject node

                    implicitWidth: treeView.width
                    implicitHeight: 30
                    indentation: 14
                    leftPadding: 4 + (depth + 1) * indentation + 2
                    rightPadding: 8
                    topPadding: 0
                    bottomPadding: 0
                    topInset: 0
                    bottomInset: 0
                    leftInset: 0
                    rightInset: 0
                    highlighted: node === sidebar.currentNode || (sidebar.dragNode !== null && row === sidebar.dropRow)

                    background: Rectangle {
                        implicitHeight: 30
                        color: delegate.highlighted ? Qt.rgba(palette.highlight.r, palette.highlight.g, palette.highlight.b, 0.22)
                             : delegate.hovered ? Qt.rgba(palette.text.r, palette.text.g, palette.text.b, 0.05) : "transparent"

                        Rectangle {
                            width: 3
                            height: parent.height
                            visible: delegate.highlighted
                            color: palette.highlight
                        }
                    }

                    indicator: Label {
                        x: 4 + delegate.depth * delegate.indentation
                        y: 0
                        width: delegate.indentation
                        height: delegate.height
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                        visible: delegate.isFolder
                        text: delegate.expanded ? "▾" : "▸"
                        color: palette.text
                        opacity: 0.7
                    }

                    contentItem: RowLayout {
                        spacing: 6
                        height: delegate.height

                        MethodLabel {
                            Layout.preferredWidth: 40
                            visible: !delegate.isFolder
                            Layout.alignment: Qt.AlignVCenter
                            method: delegate.method
                            pill: true
                        }

                        Label {
                            Layout.fillWidth: true
                            Layout.alignment: Qt.AlignVCenter
                            text: delegate.name
                            verticalAlignment: Text.AlignVCenter
                            color: palette.text
                            font.weight: delegate.isFolder ? Font.DemiBold : Font.Normal
                            elide: Text.ElideRight
                        }
                    }

                    onClicked: {
                        if (isFolder) treeView.toggleExpanded(row)
                        sidebar.nodeSelected(node)
                    }

                    DragHandler {
                        target: null
                        onActiveChanged: {
                            if (active) {
                                sidebar.dragNode = delegate.node
                            } else if (sidebar.dragNode !== null) {
                                sidebar.finishDrop()
                            }
                        }
                        onCentroidChanged: if (active) sidebar.updateDrop(centroid.scenePosition)
                    }
                }
            }

            WheelHandler {
                target: null
                acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
                onWheel: (event) => {
                    var delta = event.pixelDelta.y !== 0 ? event.pixelDelta.y : event.angleDelta.y / 2
                    var maxY = Math.max(0, treeView.contentHeight - treeView.height)
                    treeView.contentY = Math.max(0, Math.min(maxY, treeView.contentY - delta))
                }
            }

            TapHandler {
                acceptedButtons: Qt.RightButton
                onTapped: (eventPoint) => contextMenu.popupFor(sidebar.nodeAtPosition(eventPoint.scenePosition))
            }

            TapHandler {
                onTapped: (eventPoint) => {
                    if (sidebar.nodeAtPosition(eventPoint.scenePosition) === null) sidebar.nodeSelected(null)
                }
            }
        }
    }

    Label {
        x: sidebar.dragPosition.x + 12
        y: sidebar.dragPosition.y
        visible: sidebar.dragNode !== null
        text: sidebar.dragNode !== null ? sidebar.dragNode.name : ""
        padding: 4
        background: Rectangle {
            color: palette.highlight
            radius: 3
        }
        color: palette.highlightedText
    }

    Menu {
        id: contextMenu

        property QtObject node: null

        function popupFor(target) {
            node = target
            popup()
        }

        MenuItem {
            text: qsTr("New request")
            onTriggered: sidebar.newRequest(contextMenu.node)
        }

        MenuItem {
            text: qsTr("New folder")
            onTriggered: sidebar.newFolder(contextMenu.node)
        }

        MenuSeparator {}

        MenuItem {
            text: qsTr("Copy as cURL")
            enabled: contextMenu.node !== null && !contextMenu.node.isFolder
            onTriggered: sidebar.ToolTip.show(httpClient.copyAsCurl(contextMenu.node), 3000)
        }

        MenuSeparator {}

        MenuItem {
            text: qsTr("Rename")
            enabled: contextMenu.node !== null
            onTriggered: renameDialog.openFor(contextMenu.node)
        }

        MenuItem {
            text: qsTr("Duplicate")
            enabled: contextMenu.node !== null
            onTriggered: sidebar.reveal(treeModel.duplicate(contextMenu.node))
        }

        MenuItem {
            text: qsTr("Delete")
            enabled: contextMenu.node !== null
            onTriggered: deleteDialog.openFor(contextMenu.node)
        }
    }

    RenameDialog {
        id: renameDialog
    }

    EnvironmentDialog {
        id: environmentDialog
    }

    Dialog {
        id: deleteDialog

        property QtObject node: null

        function openFor(target) {
            node = target
            open()
        }

        title: qsTr("Delete")
        modal: true
        anchors.centerIn: Overlay.overlay
        standardButtons: Dialog.Yes | Dialog.No
        onAccepted: treeModel.remove(node)

        Label {
            text: deleteDialog.node === null ? "" : deleteDialog.node.isFolder
                  ? qsTr("Delete folder \"%1\" and everything in it?").arg(deleteDialog.node.name)
                  : qsTr("Delete request \"%1\"?").arg(deleteDialog.node.name)
        }
    }
}
