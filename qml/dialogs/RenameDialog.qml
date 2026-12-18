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

Dialog {
    id: renameDialog

    property QtObject node: null

    function openFor(target) {
        node = target
        nameField.text = target.name
        open()
    }

    title: qsTr("Rename")
    modal: true
    width: 400
    anchors.centerIn: Overlay.overlay
    standardButtons: Dialog.Ok | Dialog.Cancel

    onOpened: {
        nameField.forceActiveFocus()
        nameField.selectAll()
    }

    onAccepted: {
        if (node !== null && nameField.text.trim().length > 0) node.name = nameField.text.trim()
    }

    TextField {
        id: nameField
        width: parent.width
        onAccepted: renameDialog.accept()
    }
}
