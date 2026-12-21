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
import QtQuick.Controls.Material

QtObject {
    // DigiSpot family palette: deep navy with sky blue, shared with the DigiSpot hotspot
    readonly property color bg: "#061426"
    readonly property color surface: "#12294A"
    readonly property color surface2: "#0C2039"
    readonly property color surface3: "#1B3A63"
    readonly property color stroke: "#1E3E66"
    readonly property color strokeStrong: "#35608F"
    readonly property color text: "#EAF3FF"
    readonly property color textMuted: "#9DB8D6"
    readonly property color accent: "#4DACFF"
    readonly property color accentStrong: "#1B6BDB" // white text passes contrast
    readonly property color success: "#3DDC97"
    readonly property color danger: "#FF6B7A"
    readonly property color dangerStrong: "#CF2F45"
    readonly property color warning: "#FFC24D"

    readonly property color txIdle: "#1B6BDB"
    readonly property color txIdleBorder: "#4DACFF"
    readonly property color txLive: "#CF2F45"
    readonly property color txLiveBorder: "#FF6B7A"

    readonly property int rSm: 14
    readonly property int rMd: 20
    readonly property int rLg: 26

    readonly property int s1: 4
    readonly property int s2: 8
    readonly property int s3: 12
    readonly property int s4: 16
    readonly property int s5: 20
    readonly property int s6: 24

    // Minimum comfortable touch target (Material)
    readonly property int controlHeight: 46
    // Forms read poorly when stretched across a tablet/desktop window
    readonly property int maxContentWidth: 860
    // Width at which the navigation drawer docks as a permanent sidebar
    readonly property int dockedNavBreakpoint: 900

    readonly property int fsCaption: 12
    readonly property int fsSmall: 13
    readonly property int fsBody: 14
    readonly property int fsTitle: 18

    readonly property int durFast: 110
    readonly property int durMed: 180

    function tint(c, a) { return Qt.rgba(c.r, c.g, c.b, a) }
}
