/*
    Copyright (C) 2025 Rohith Namboothiri
    Modification Copyright (C) 2026 M8NLR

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

import "../components"
import "../theme"

Page {
    id: page
    title: qsTr("About")
    padding: 0

    required property var digispottalkRef
    property Component headerActions: null
    readonly property bool androidBuild: Qt.platform.os === "android"
    readonly property bool windowsBuild: Qt.platform.os === "windows"

    Tokens { id: t }

    background: Rectangle { color: t.bg }

    readonly property string buildVer: page.digispottalkRef ? page.digispottalkRef.get_software_build() : ""
    readonly property string updatePhase: page.digispottalkRef ? (page.digispottalkRef.appUpdatePhase || "") : ""
    readonly property string updateAvailable: page.digispottalkRef ? (page.digispottalkRef.appUpdateAvailable || "") : ""
    readonly property bool updateNewer: page.digispottalkRef ? !!page.digispottalkRef.appUpdateNewer : false
    readonly property int updatePercent: page.digispottalkRef ? page.digispottalkRef.appUpdatePercent : -1
    readonly property string updateDetail: page.digispottalkRef ? (page.digispottalkRef.appUpdateDetail || "") : ""

    readonly property string availableLabel: {
        if (page.updatePhase === "checking")
            return qsTr("Checking…")
        if (page.updatePhase === "failed")
            return qsTr("Check Failed")
        if (page.updatePhase === "downloading")
            return page.updateAvailable !== "" ? page.updateAvailable : qsTr("Downloading…")
        if (page.updateNewer && page.updateAvailable !== "")
            return page.updateAvailable
        if (page.updatePhase === "ready")
            return qsTr("None")
        return qsTr("Checking…")
    }

    readonly property string updateButtonText: {
        if (page.updatePhase === "downloading") {
            if (page.updatePercent >= 0)
                return qsTr("Update %1%").arg(page.updatePercent)
            return qsTr("Update…")
        }
        return qsTr("Update")
    }

    // App2026 keeps visited pages alive in a Loader, so onCompleted only runs on the
    // first About visit. Recheck whenever this page becomes current again.
    readonly property bool aboutCurrent: parent && parent.isCurrent === true

    function requestUpdateCheck() {
        if (page.androidBuild && page.digispottalkRef)
            page.digispottalkRef.check_app_update()
    }

    Component.onCompleted: page.requestUpdateCheck()
    onAboutCurrentChanged: if (page.aboutCurrent) page.requestUpdateCheck()

    Connections {
        target: page.digispottalkRef
        enabled: !!page.digispottalkRef
        function onConfig_transfer(result, detail) {
            settingsDetail.text = detail || ""
            settingsDetail.warning = (result === "failed")
        }
    }

    Flickable {
        id: flick
        anchors.fill: parent
        contentWidth: width
        contentHeight: contentColumn.implicitHeight + 40
        boundsBehavior: Flickable.DragOverBounds
        ScrollIndicator.vertical: ScrollIndicator {}

        ColumnLayout {
            id: contentColumn
            x: Math.max(10, (flick.width - width) / 2)
            y: 12
            width: Math.min(flick.width - 20, 640)
            spacing: 12

            AppCard {
                Layout.fillWidth: true
                ColumnLayout {
                    anchors.fill: parent
                    spacing: 10

                    Image {
                        id: aboutWhiteLogo
                        readonly property real targetW: Math.min(Math.max(180, parent.width - 24), 260)
                        source: "qrc:/DigiSpotTalk/images/digispottalk_logo_white.png"
                        sourceSize.width: 684
                        sourceSize.height: 228
                        Layout.preferredWidth: targetW
                        Layout.preferredHeight: Math.round(targetW * 341 / 1024)
                        Layout.topMargin: 4
                        Layout.alignment: Qt.AlignHCenter
                        fillMode: Image.PreserveAspectFit
                        smooth: true
                        asynchronous: true
                        onStatusChanged: {
                            if (status === Image.Error) {
                                source = Qt.resolvedUrl("../../images/digispottalk_logo_white.png")
                            }
                        }
                    }

                    Label {
                        text: {
                            if (page.buildVer === "") {
                                if (page.androidBuild) return qsTr("Android build")
                                if (page.windowsBuild) return qsTr("Windows build")
                                return qsTr("Desktop build")
                            }
                            if (page.androidBuild)
                                return qsTr("Android build - V%1").arg(page.buildVer)
                            if (page.windowsBuild)
                                return qsTr("Windows build - V%1").arg(page.buildVer)
                            return qsTr("Desktop build - V%1").arg(page.buildVer)
                        }
                        font.pixelSize: t.fsBody
                        color: t.text
                        opacity: 0.9
                        Layout.alignment: Qt.AlignHCenter
                    }

                    Rectangle { Layout.fillWidth: true; Layout.topMargin: 4; Layout.preferredHeight: 1; color: t.stroke }

                    GridLayout {
                        Layout.fillWidth: true
                        columns: 2
                        columnSpacing: 12
                        rowSpacing: 4

                        Label { text: qsTr("Architecture"); color: t.textMuted; font.pixelSize: t.fsSmall }
                        Label { Layout.fillWidth: true; text: page.digispottalkRef ? page.digispottalkRef.get_arch() : ""; color: t.text; font.pixelSize: t.fsSmall; elide: Text.ElideRight }
                        Label { text: qsTr("Build ABI"); color: t.textMuted; font.pixelSize: t.fsSmall }
                        Label { Layout.fillWidth: true; text: page.digispottalkRef ? page.digispottalkRef.get_build_abi() : ""; color: t.text; font.pixelSize: t.fsSmall; elide: Text.ElideRight }
                        Label { text: qsTr("Software"); color: t.textMuted; font.pixelSize: t.fsSmall }
                        Label { Layout.fillWidth: true; text: page.buildVer; color: t.text; font.pixelSize: t.fsSmall; elide: Text.ElideRight }
                    }
                }
            }

            AppCard {
                visible: page.androidBuild
                Layout.fillWidth: true
                ColumnLayout {
                    anchors.fill: parent
                    spacing: 10

                    Label { text: qsTr("Updates"); font.pixelSize: 15; font.bold: true; color: t.text }

                    GridLayout {
                        Layout.fillWidth: true
                        columns: 2
                        columnSpacing: 12
                        rowSpacing: 6

                        Label { text: qsTr("Current version"); color: t.textMuted; font.pixelSize: t.fsSmall }
                        Label { Layout.fillWidth: true; text: page.buildVer; color: t.text; font.pixelSize: t.fsSmall; elide: Text.ElideRight }
                        Label { text: qsTr("Available update"); color: t.textMuted; font.pixelSize: t.fsSmall }
                        Label { Layout.fillWidth: true; text: page.availableLabel; color: t.text; font.pixelSize: t.fsSmall; elide: Text.ElideRight }
                    }

                    Label {
                        Layout.fillWidth: true
                        visible: page.updateDetail !== ""
                        wrapMode: Text.WordWrap
                        font.pixelSize: t.fsSmall
                        color: t.warning
                        text: page.updateDetail
                    }

                    AppButton {
                        Layout.fillWidth: true
                        text: page.updateButtonText
                        glyph: "\uf019"
                        tone: page.updateNewer && page.updatePhase !== "downloading" ? "primary" : "neutral"
                        enabled: page.updateNewer && page.updatePhase !== "downloading"
                        onClicked: if (page.digispottalkRef) page.digispottalkRef.install_app_update()
                    }
                }
            }

            AppCard {
                Layout.fillWidth: true
                ColumnLayout {
                    anchors.fill: parent
                    spacing: 10

                    Label { text: qsTr("Settings"); font.pixelSize: 15; font.bold: true; color: t.text }

                    Label {
                        Layout.fillWidth: true
                        wrapMode: Text.WordWrap
                        font.pixelSize: t.fsSmall
                        color: t.textMuted
                        text: qsTr("Export writes a copy you can keep (new file, or replace an existing one after confirm). The settings in the app stay where they are. Restore is the only button that puts a file back, and it keeps any settings this version already has. The file includes your hotspot passwords.")
                    }

                    Label {
                        id: settingsDetail
                        Layout.fillWidth: true
                        visible: text !== ""
                        property bool warning: false
                        wrapMode: Text.WordWrap
                        font.pixelSize: t.fsSmall
                        color: warning ? t.warning : t.textMuted
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 10
                        AppButton {
                            Layout.fillWidth: true
                            text: qsTr("Export settings")
                            glyph: "\uf0c7"
                            tone: "primary"
                            onClicked: if (page.digispottalkRef) page.digispottalkRef.save_config()
                        }
                        AppButton {
                            Layout.fillWidth: true
                            text: qsTr("Restore settings")
                            glyph: "\uf0e2"
                            onClicked: if (page.digispottalkRef) page.digispottalkRef.restore_config()
                        }
                    }
                }
            }

            AppCard {
                Layout.fillWidth: true
                ColumnLayout {
                    anchors.fill: parent
                    spacing: 10

                    Label { text: qsTr("Copyright & License"); font.pixelSize: 15; font.bold: true; color: t.text }

                    Label {
                        Layout.fillWidth: true
                        wrapMode: Text.WordWrap
                        font.pixelSize: t.fsSmall
                        color: t.text
                        opacity: 0.9
                        lineHeight: 1.3
                        text: qsTr("Original Copyright (C) 2019-2021 Doug McLain AD8DP\n\n" +
                                     "Upstream Copyright (C) 2024 Rohith Namboothiri VU3LVO\n\n" +
                                     "Modification Copyright (C) 2026 M8NLR\n\n" +
                                     "This program is free software: you can redistribute it and/or modify " +
                                     "it under the terms of the GNU General Public License as published by " +
                                     "the Free Software Foundation, either version 3 of the License, or " +
                                     "(at your option) any later version.\n\n" +
                                     "This program is distributed in the hope that it will be useful, " +
                                     "but WITHOUT ANY WARRANTY; without even the implied warranty of " +
                                     "MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the " +
                                     "GNU General Public License for more details.\n\n" +
                                     "You should have received a copy of the GNU General Public License " +
                                     "along with this program. If not, see https://www.gnu.org/licenses/.")
                    }

                    AppButton {
                        Layout.fillWidth: true
                        text: qsTr("View GPL License")
                        glyph: "\uf08e"
                        onClicked: Qt.openUrlExternally("https://www.gnu.org/licenses/")
                    }
                }
            }

            AppCard {
                Layout.fillWidth: true
                ColumnLayout {
                    anchors.fill: parent
                    spacing: 8

                    Label { text: qsTr("Important Notice"); font.pixelSize: 15; font.bold: true; color: t.warning }

                    Label {
                        Layout.fillWidth: true
                        wrapMode: Text.WordWrap
                        font.pixelSize: t.fsSmall
                        color: t.text
                        opacity: 0.9
                        lineHeight: 1.3
                        text: {
                            if (page.androidBuild)
                                return qsTr("This Android version is made by M8NLR and is available for public release. It tracks the upstream DroidStar work of Rohith Namboothiri VU3LVO, based on the original app by Doug McLain AD8DP.")
                            if (page.windowsBuild)
                                return qsTr("This Windows version is made by M8NLR and is available for public release. It uses the same app UI as the Android line, with USB AMBE and MMDVM dongle support from the original DroidStar desktop path, tracking upstream work by Rohith Namboothiri VU3LVO and Doug McLain AD8DP.")
                            return qsTr("This version is made by M8NLR. It tracks the upstream DroidStar work of Rohith Namboothiri VU3LVO, based on the original app by Doug McLain AD8DP.")
                        }
                    }
                }
            }

            AppCard {
                Layout.fillWidth: true
                ColumnLayout {
                    anchors.fill: parent
                    spacing: 10

                    Label { text: qsTr("Project Links"); font.pixelSize: 15; font.bold: true; color: t.text }

                    AppButton {
                        Layout.fillWidth: true
                        text: qsTr("GitHub Project Page")
                        glyph: "\uf09b"
                        onClicked: Qt.openUrlExternally("https://github.com/sappsys/DigiSpot-Talk")
                    }
                }
            }

            Item { Layout.preferredHeight: 20 }
        }
    }
}
