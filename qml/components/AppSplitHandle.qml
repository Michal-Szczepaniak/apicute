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

Rectangle {
    id: handle

    implicitWidth: 1
    implicitHeight: 1
    color: SplitHandle.pressed || SplitHandle.hovered ? palette.highlight : Qt.rgba(palette.text.r, palette.text.g, palette.text.b, 0.12)

    containmentMask: Item {
        x: (handle.width - width) / 2
        y: (handle.height - height) / 2
        width: Math.max(handle.width, handle.height > handle.width ? 7 : handle.width)
        height: Math.max(handle.height, handle.width > handle.height ? 7 : handle.height)
    }
}
