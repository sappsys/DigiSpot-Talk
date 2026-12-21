/*
    Copyright (C) 2026 M8NLR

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

import "../theme"

// Phone navigation bar: the pages used while operating, plus "More" for the full menu.
Rectangle {
    id: root

    property string currentKey: ""
    property int unread: 0        // unread messages
    property int liveCount: 0     // favourite talkgroups on air
    signal picked(string key)
    signal moreRequested()

    readonly property var items: [
        { key: "main",     title: qsTr("Home"),     icon: "\uf015" },
        { key: "scan",     title: qsTr("Scan"),     icon: "\uf002" },
        { key: "messages", title: qsTr("Messages"), icon: "\uf0e0" },
        { key: "qso",      title: qsTr("QSO"),      icon: "\uf2b9" },
        { key: "more",     title: qsTr("More"),     icon: "\uf0c9" }
    ]
    // Anything without its own tab lives under More
    readonly property string activeKey: ["main", "scan", "messages", "qso"].indexOf(currentKey) >= 0 ? currentKey : "more"

    Tokens { id: t }

    // Room for the gesture bar and, in landscape, the camera cutout
    property real insetBottom: 0
    property real insetLeft: 0
    property real insetRight: 0

    implicitHeight: 64 + insetBottom
    color: t.surface2

    Rectangle { width: parent.width; height: 1; color: t.stroke }

    Row {
        id: tabRow
        anchors.fill: parent
        anchors.bottomMargin: root.insetBottom
        anchors.leftMargin: root.insetLeft
        anchors.rightMargin: root.insetRight

        Repeater {
            model: root.items
            delegate: Item {
                id: tab
                required property var modelData
                readonly property bool active: root.activeKey === modelData.key
                readonly property int count: modelData.key === "messages" ? root.unread
                                           : modelData.key === "scan" ? root.liveCount : 0
                width: tabRow.width / root.items.length
                height: tabRow.height

                Accessible.role: Accessible.PageTab
                Accessible.name: count > 0 ? modelData.title + " " + count : modelData.title
                Accessible.selected: active
                Accessible.onPressAction: tab.activate()

                function activate() {
                    if (modelData.key === "more") root.moreRequested()
                    else root.picked(modelData.key)
                }

                Rectangle {
                    id: pill
                    y: 8
                    anchors.horizontalCenter: parent.horizontalCenter
                    width: 56; height: 30; radius: 15
                    color: tab.active ? t.tint(t.accent, 0.20) : (tabMouse.pressed ? t.surface3 : "transparent")
                    Behavior on color { ColorAnimation { duration: t.durMed } }

                    Label {
                        anchors.centerIn: parent
                        text: tab.modelData.icon
                        font.family: "FontAwesome"
                        font.pixelSize: 17
                        color: tab.active ? t.accent : t.textMuted
                    }

                    Rectangle {
                        visible: tab.count > 0
                        x: parent.width / 2 + 5
                        y: -2
                        height: 17
                        width: Math.max(17, countLabel.implicitWidth + 8)
                        radius: 8.5
                        color: tab.modelData.key === "messages" ? t.dangerStrong : t.success
                        Label {
                            id: countLabel
                            anchors.centerIn: parent
                            text: tab.count > 99 ? "99+" : tab.count
                            font.pixelSize: 11
                            font.bold: true
                            color: tab.modelData.key === "messages" ? "white" : t.bg
                        }
                    }
                }

                Label {
                    anchors.top: pill.bottom
                    anchors.topMargin: 2
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: tab.modelData.title
                    font.pixelSize: 12
                    font.weight: tab.active ? Font.DemiBold : Font.Normal
                    color: tab.active ? t.text : t.textMuted
                }

                MouseArea {
                    id: tabMouse
                    anchors.fill: parent
                    onClicked: tab.activate()
                }
            }
        }
    }
}
