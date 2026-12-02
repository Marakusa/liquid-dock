// SPDX-License-Identifier: GPL-2.0-or-later
// One of the bar's own symbols (icons/*.svg), in the text colour by default. The files are white;
// any other tint is applied with a colour effect.
import QtQuick
import QtQuick.Effects
import org.kde.liquidshell

Image {
    id: icon

    property string name
    property color tint: Appearance.foreground

    source: name ? Qt.resolvedUrl("icons/" + name + ".svg") : ""
    sourceSize: Qt.size(18 * Screen.devicePixelRatio, 18 * Screen.devicePixelRatio)
    width: 18
    height: 18
    smooth: true

    layer.enabled: !Qt.colorEqual(tint, "white")
    layer.effect: MultiEffect {
        brightness: -1
        colorization: 1
        colorizationColor: icon.tint
    }
}
