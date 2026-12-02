// SPDX-License-Identifier: GPL-2.0-or-later
// A macOS-style toggle switch.
import QtQuick
import org.kde.liquidshell

MouseArea {
    id: toggle

    property bool checked: false
    signal toggled(bool checked)

    implicitWidth: 32
    implicitHeight: 19
    onClicked: toggled(!checked)

    Rectangle {
        anchors.fill: parent
        radius: height / 2
        color: toggle.checked ? Appearance.accent : Appearance.control
        Behavior on color { ColorAnimation { duration: 150 } }

        Rectangle {
            width: parent.height - 3
            height: width
            radius: width / 2
            y: 1.5
            x: toggle.checked ? parent.width - width - 1.5 : 1.5
            color: Appearance.foreground
            Behavior on x { NumberAnimation { duration: 150; easing.type: Easing.OutCubic } }
        }
    }
}
