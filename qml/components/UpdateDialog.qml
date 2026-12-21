/*
    Copyright (C) 2026 M8NLR

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import "../theme"

// "A new version is available": download, install and restart, or later.
AppDialog {
    id: root

    bottomPadding: 18

    property var backend: null
    readonly property string phase: backend ? backend.appUpdatePhase : ""
    readonly property bool busy: phase === "downloading" || phase === "installing"
    readonly property bool failed: phase === "failed"

    Tokens { id: t }

    title: failed ? qsTr("Update not installed") : qsTr("DigiSpot Talk %1 is available").arg(backend ? backend.appUpdateAvailable : "")
    closePolicy: busy ? Popup.NoAutoClose : (Popup.CloseOnEscape | Popup.CloseOnPressOutside)

    contentItem: ColumnLayout {
        spacing: 14

        Label {
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            color: t.textMuted
            font.pixelSize: t.fsBody
            text: root.failed ? (root.backend.appUpdateDetail || qsTr("Something went wrong. Try again, or download it yourself."))
                : root.phase === "installing" ? qsTr("Installing. The app will restart by itself.")
                : root.phase === "downloading" ? qsTr("Downloading… %1%").arg(Math.max(0, root.backend.appUpdatePercent))
                : qsTr("You have version %1. The update downloads, installs and restarts the app. Your settings are kept, and any connection is closed.")
                      .arg(root.backend ? root.backend.get_software_build() : "")
        }

        ProgressBar {
            Layout.fillWidth: true
            visible: root.busy
            indeterminate: root.phase === "installing"
            value: root.backend ? root.backend.appUpdatePercent / 100 : 0
        }

        RowLayout {
            Layout.fillWidth: true
            visible: !root.busy
            spacing: 10

            AppButton {
                Layout.fillWidth: true
                tone: "neutral"
                text: root.failed ? qsTr("Close") : qsTr("Later")
                onClicked: root.close()
            }
            AppButton {
                Layout.fillWidth: true
                tone: "primary"
                text: root.failed ? qsTr("Releases page") : qsTr("Update now")
                onClicked: {
                    if (root.failed) {
                        Qt.openUrlExternally("https://github.com/sappsys/DigiSpot-Talk/releases/latest")
                        root.close()
                    } else {
                        root.backend.install_app_update()
                    }
                }
            }
        }
    }
}
