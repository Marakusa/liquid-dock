// SPDX-License-Identifier: GPL-2.0-or-later
// A macOS (Tahoe) style toggle switch: a wide track with a pill-shaped knob.
import QtQuick
import org.kde.liquidshell

MouseArea {
    id: toggle

    property bool checked: false
    signal toggled(bool checked)

    implicitWidth: 40
    implicitHeight: 24
    onClicked: toggled(!checked)

    Rectangle {
        anchors.fill: parent
        radius: height / 2
        color: toggle.checked ? Appearance.accent : Appearance.control
        Behavior on color { ColorAnimation { duration: 150 } }

        Rectangle {
            readonly property real inset: 2
            width: 24 + (toggle.pressed ? 3 : 0)
            height: parent.height - 2 * inset
            radius: height / 2
            y: inset
            x: toggle.checked ? parent.width - width - inset : inset
            color: "white"
            border.width: 0.5
            border.color: Qt.rgba(0, 0, 0, 0.12)
            Behavior on x { NumberAnimation { duration: 160; easing.type: Easing.OutCubic } }
            Behavior on width { NumberAnimation { duration: 120 } }
        }
    }
}
