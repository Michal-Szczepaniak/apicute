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
    id: structuredView

    property string text
    property string format
    property var expandedPaths: null
    property bool restorePending: false
    readonly property bool dark: palette.base.hslLightness < 0.5

    function typeColor(type) {
        switch (type) {
        case "string": return dark ? "#ce9178" : "#a31515"
        case "number": return dark ? "#b5cea8" : "#098658"
        case "bool":
        case "null": return dark ? "#569cd6" : "#0000ff"
        case "attribute": return dark ? "#9cdcfe" : "#e50000"
        default: return palette.text
        }
    }

    function saveExpanded() {
        if (treeView.rows === 0) return
        var paths = []
        for (var row = 0; row < treeView.rows; row++) {
            if (treeView.isExpanded(row)) paths.push(structuredModel.pathAt(treeView.index(row, 0)))
        }
        expandedPaths = paths
    }

    function requestRestore() {
        restorePending = true
        Qt.callLater(tryRestore)
    }

    function tryRestore() {
        if (!restorePending || treeView.rows === 0) return
        restorePending = false
        restoreExpanded()
    }

    function restoreExpanded() {
        if (expandedPaths === null) {
            treeView.expandRecursively(-1, 1)
            return
        }

        for (var path of expandedPaths) {
            var index = structuredModel.indexForPath(path)
            if (!index.valid) continue
            treeView.expandToIndex(index)
            var row = treeView.rowAtIndex(index)
            if (row >= 0 && !treeView.isExpanded(row)) treeView.expand(row)
        }
    }

    function itemAtPosition(scenePosition) {
        var cell = treeView.cellAtPosition(treeView.contentItem.mapFromItem(null, scenePosition), true)
        return cell.y >= 0 ? structuredModel.itemAt(treeView.index(cell.y, 0)) : null
    }

    spacing: 0

    onTextChanged: {
        saveExpanded()
        structuredModel.text = text
    }

    onFormatChanged: {
        saveExpanded()
        structuredModel.format = format
    }

    StructuredTreeModel {
        id: structuredModel
        onModelReset: structuredView.requestRestore()
    }

    SectionBar {
        Layout.fillWidth: true
        implicitHeight: 36

        Button {
            text: qsTr("Expand all")
            flat: true
            onClicked: treeView.expandRecursively()
        }

        Button {
            text: qsTr("Collapse all")
            flat: true
            onClicked: treeView.collapseRecursively()
        }

        Item {
            Layout.fillWidth: true
            visible: structuredModel.error === ""
        }

        Label {
            Layout.fillWidth: true
            visible: structuredModel.error !== ""
            text: structuredModel.error
            color: "#e53e3e"
            elide: Text.ElideRight
        }
    }

    Item {
        Layout.fillWidth: true
        Layout.fillHeight: true

        TreeView {
            id: treeView
            anchors.fill: parent
            clip: true
            model: structuredModel
            boundsBehavior: Flickable.StopAtBounds
            onRowsChanged: structuredView.tryRestore()

            ScrollBar.vertical: AppScrollBar {}
            ScrollBar.horizontal: AppScrollBar {}

            delegate: TreeViewDelegate {
                id: delegate

                required property string key
                required property string value
                required property string type
                required property int childCount

                implicitWidth: Math.max(treeView.width, contentItem.implicitWidth + leftPadding + rightPadding)

                contentItem: Row {
                    spacing: 6

                    Label {
                        visible: delegate.key !== ""
                        text: delegate.type === "element" ? "<" + delegate.key + ">" : delegate.key + ":"
                        font: fixedFont
                        color: structuredView.dark ? "#9cdcfe" : "#0451a5"
                    }

                    Label {
                        font: fixedFont
                        opacity: delegate.childCount > 0 ? 0.6 : 1
                        color: structuredView.typeColor(delegate.type)
                        text: {
                            if (delegate.type === "object") return "{" + delegate.childCount + "}"
                            if (delegate.type === "array") return "[" + delegate.childCount + "]"
                            if (delegate.type === "string") return "\"" + delegate.value + "\""
                            if (delegate.childCount > 0 && delegate.value === "") return "(" + delegate.childCount + ")"
                            return delegate.value
                        }
                    }
                }
            }
        }

        TapHandler {
            acceptedButtons: Qt.RightButton
            onTapped: (eventPoint) => {
                var item = structuredView.itemAtPosition(eventPoint.scenePosition)
                if (item !== null) itemMenu.popupFor(item)
            }
        }
    }

    Menu {
        id: itemMenu

        property var item: null

        function popupFor(target) {
            item = target
            popup()
        }

        MenuItem {
            text: qsTr("Copy value")
            onTriggered: structuredModel.copy(itemMenu.item.value)
        }

        MenuItem {
            text: qsTr("Copy key")
            onTriggered: structuredModel.copy(itemMenu.item.key)
        }

        MenuItem {
            text: qsTr("Copy path")
            onTriggered: structuredModel.copy(itemMenu.item.path)
        }
    }
}
