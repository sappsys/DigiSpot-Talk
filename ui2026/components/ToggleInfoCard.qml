/*
    Copyright (C) 2025 Rohith Namboothiri

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with this program.  If not, see <https://www.gnu.org/licenses/>.
*/

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import "../theme"

// Toggle card used by the Vocoder & Gain and Audio Clarity grids on the main page.
// Tap toggles; press-and-hold or the info button asks for the long description.
// info: { title, subtitle, badge, icon, checked, desc }
Rectangle {
    id: card

    property var info: ({})
    readonly property bool checked: !!(info && info.checked)

    signal toggleRequested()
    signal infoRequested()

    Tokens { id: t }

    implicitHeight: cardCol.implicitHeight + 18
    radius: 10
    color: checked ? t.tint(t.accent, 0.16)
         : (cardMouse.pressed ? t.surface3 : t.surface2)
    border.color: checked ? t.accent : t.stroke
    border.width: 1
    scale: cardMouse.pressed ? 0.98 : 1.0
    Behavior on color { ColorAnimation { duration: t.durFast } }
    Behavior on border.color { ColorAnimation { duration: t.durFast } }
    Behavior on scale { NumberAnimation { duration: t.durFast; easing.type: Easing.OutCubic } }

    Accessible.role: Accessible.CheckBox
    Accessible.name: (card.info.title || "") + ". " + (card.info.subtitle || "")
    Accessible.description: card.info.desc || ""
    Accessible.checkable: true
    Accessible.checked: card.checked
    Accessible.onToggleAction: card.toggleRequested()
    Accessible.onPressAction: card.toggleRequested()

    ColumnLayout {
        id: cardCol
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: 9
        spacing: 4

        RowLayout {
            Layout.fillWidth: true
            spacing: 6

            Rectangle {
                radius: 5
                implicitHeight: 18
                implicitWidth: badgeRow.implicitWidth + 10
                color: card.checked ? t.tint(t.accent, 0.25) : t.surface3
                border.color: card.checked ? t.tint(t.accent, 0.6) : t.stroke
                border.width: 1

                Row {
                    id: badgeRow
                    anchors.centerIn: parent
                    spacing: 4
                    Label {
                        text: card.info.icon || ""
                        font.family: "FontAwesome"
                        font.pixelSize: 10
                        color: card.checked ? t.accent : t.textMuted
                        anchors.verticalCenter: parent.verticalCenter
                    }
                    Label {
                        text: card.info.badge || ""
                        font.pixelSize: t.fsCaption - 1
                        font.bold: true
                        color: card.checked ? t.text : t.textMuted
                        anchors.verticalCenter: parent.verticalCenter
                    }
                }
            }

            Item { Layout.fillWidth: true }

            Label {
                text: card.checked ? qsTr("ON") : qsTr("OFF")
                font.pixelSize: t.fsCaption - 1
                font.bold: true
                color: card.checked ? t.success : t.textMuted
            }

            Rectangle {
                implicitWidth: 20
                implicitHeight: 20
                radius: 10
                color: infoTap.pressed ? t.surface3 : "transparent"
                Label {
                    anchors.centerIn: parent
                    text: "\uf05a"
                    font.family: "FontAwesome"
                    font.pixelSize: 11
                    color: t.textMuted
                }
                Accessible.role: Accessible.Button
                Accessible.name: qsTr("About %1").arg(card.info.title || "")
                Accessible.onPressAction: card.infoRequested()

                MouseArea {
                    id: infoTap
                    anchors.fill: parent
                    // 20 px visual, 36 px hit area (the whole card is also a press-and-hold target)
                    anchors.margins: -8
                    z: 2
                    cursorShape: Qt.PointingHandCursor
                    onClicked: card.infoRequested()
                }
            }
        }

        Label {
            Layout.fillWidth: true
            text: card.info.title || ""
            font.pixelSize: t.fsSmall + 1
            font.bold: true
            color: t.text
            elide: Text.ElideRight
        }

        Label {
            Layout.fillWidth: true
            Layout.preferredWidth: 1
            text: card.info.subtitle || ""
            font.pixelSize: t.fsCaption
            color: t.textMuted
            wrapMode: Text.WordWrap
            maximumLineCount: 2
            elide: Text.ElideRight
        }
    }

    MouseArea {
        id: cardMouse
        anchors.fill: parent
        hoverEnabled: Qt.platform.os !== "ios" && Qt.platform.os !== "android"
        pressAndHoldInterval: 360
        cursorShape: Qt.PointingHandCursor
        onClicked: card.toggleRequested()
        onPressAndHold: card.infoRequested()
    }

    ToolTip {
        visible: cardMouse.hoverEnabled && cardMouse.containsMouse && !cardMouse.pressed
        delay: 500
        timeout: 5000
        text: card.info.desc || ""
    }
}
