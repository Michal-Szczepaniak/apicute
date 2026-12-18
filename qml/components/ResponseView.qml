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

Item {
    id: responseView

    property QtObject request: null
    readonly property QtObject response: request ? request.response : null
    readonly property bool busy: request !== null && request.busy
    readonly property bool structured: response !== null && response.format !== ""
    readonly property bool hasBody: response !== null && response.error === ""
    property int bodyMode: 1
    readonly property int effectiveBodyMode: structured ? bodyMode : 0

    function formatSize(bytes) {
        if (bytes < 1024) return bytes + " B"
        if (bytes < 1024 * 1024) return (bytes / 1024).toFixed(1) + " KB"
        return (bytes / 1024 / 1024).toFixed(1) + " MB"
    }

    function formatTime(ms) {
        return ms < 1000 ? ms + " ms" : (ms / 1000).toFixed(2) + " s"
    }

    function statusColor(code) {
        if (code >= 500 || code === 0) return "#e53e3e"
        if (code >= 400) return "#dd6b20"
        if (code >= 300) return "#3182ce"
        return "#38a169"
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        RowLayout {
            Layout.fillWidth: true
            Layout.preferredHeight: 52
            Layout.leftMargin: 12
            Layout.rightMargin: 8
            spacing: 8

            BusyIndicator {
                Layout.preferredWidth: 28
                Layout.preferredHeight: 28
                visible: running
                running: responseView.busy
            }

            Label {
                visible: responseView.busy
                opacity: 0.7
                text: qsTr("Sending…")
            }

            Pill {
                visible: responseView.response !== null && !responseView.busy
                solid: true
                tint: responseView.response === null ? palette.text : responseView.statusColor(responseView.response.statusCode)
                font.pointSize: Qt.application.font.pointSize
                padding: 4
                leftPadding: 8
                rightPadding: 8
                text: responseView.response === null ? "" : responseView.response.error !== ""
                      ? qsTr("Error")
                      : responseView.response.statusCode + " " + responseView.response.reasonPhrase
            }

            Pill {
                visible: responseView.hasBody && !responseView.busy
                font.pointSize: Qt.application.font.pointSize
                padding: 4
                leftPadding: 8
                rightPadding: 8
                text: responseView.response === null ? "" : responseView.formatTime(responseView.response.elapsed)
            }

            Pill {
                visible: responseView.hasBody && !responseView.busy
                font.pointSize: Qt.application.font.pointSize
                padding: 4
                leftPadding: 8
                rightPadding: 8
                text: responseView.response === null ? "" : responseView.formatSize(responseView.response.size)
            }

            Label {
                Layout.fillWidth: true
                text: responseView.response === null || responseView.busy ? "" : responseView.response.error !== "" ? responseView.response.error : responseView.response.note
                color: responseView.response !== null && responseView.response.error !== "" ? "#e53e3e" : palette.text
                opacity: responseView.response !== null && responseView.response.error !== "" ? 1.0 : 0.7
                elide: Text.ElideRight
            }

            Button {
                visible: responseView.response !== null && responseView.response.size > 0
                text: qsTr("Save body…")
                onClicked: saveDialog.open()
            }
        }

        Separator {
            Layout.fillWidth: true
        }

        AppTabBar {
            id: tabs
            Layout.fillWidth: true
            visible: responseView.hasBody

            AppTabButton {
                text: qsTr("Body")
            }

            AppTabButton {
                text: qsTr("Headers")
                badge: responseView.response ? responseView.response.headers.length : ""
            }

            AppTabButton {
                text: qsTr("Cookies")
                badge: responseView.response && responseView.response.cookies.length > 0 ? responseView.response.cookies.length : ""
            }
        }

        StackLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: tabs.visible
            currentIndex: tabs.currentIndex

            ColumnLayout {
                spacing: 0

                SectionBar {
                    Layout.fillWidth: true
                    visible: responseView.structured || (responseView.response !== null && (responseView.response.binary || responseView.response.truncated))

                    SegmentedControl {
                        visible: responseView.structured
                        model: [qsTr("Raw"), qsTr("Pretty"), qsTr("Tree")]
                        currentIndex: responseView.effectiveBodyMode
                        onActivated: (index) => responseView.bodyMode = index
                    }

                    Pill {
                        visible: responseView.structured
                        text: responseView.response ? responseView.response.format.toUpperCase() : ""
                    }

                    Label {
                        Layout.fillWidth: true
                        visible: responseView.response !== null && (responseView.response.binary || responseView.response.truncated)
                        elide: Text.ElideRight
                        opacity: 0.7
                        text: responseView.response === null ? "" : responseView.response.binary
                              ? qsTr("Binary body (%1), use \"Save body…\"").arg(responseView.response.contentType)
                              : qsTr("Body is too big, showing only the beginning")
                    }

                    Item {
                        Layout.fillWidth: true
                    }
                }

                CodeEditor {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    visible: responseView.effectiveBodyMode === 0
                    readOnly: true
                    wrap: true
                    text: visible && responseView.response ? responseView.response.text : ""
                }

                CodeEditor {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    visible: responseView.effectiveBodyMode === 1
                    readOnly: true
                    language: visible ? responseView.response.format : ""
                    text: visible ? responseView.response.prettyText : ""
                }

                StructuredView {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    visible: responseView.effectiveBodyMode === 2
                    format: visible ? responseView.response.format : ""
                    text: visible ? responseView.response.text : ""
                }
            }

            PropertyTable {
                model: responseView.response ? responseView.response.headers : []
                emptyText: qsTr("No headers")
            }

            PropertyTable {
                model: responseView.response ? responseView.response.cookies : []
                emptyText: qsTr("No cookies")
                showDetails: true
            }
        }

        Label {
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: responseView.response === null && !responseView.busy
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            opacity: 0.5
            text: qsTr("Press Send or Ctrl+Enter")
        }

        Item {
            Layout.fillHeight: true
            visible: !tabs.visible && (responseView.response !== null || responseView.busy)
        }
    }

    FileDialog {
        id: saveDialog
        fileMode: FileDialog.SaveFile
        onAccepted: responseView.response.saveBody(selectedFile)
    }
}
