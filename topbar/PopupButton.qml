// SPDX-License-Identifier: GPL-2.0-or-later
// A plain text row at the bottom of a popup ("Sound Settings…").
import QtQuick
import QtQuick.Layouts
import org.kde.liquidshell

MouseArea {
    id: button

    property string text

    Layout.fillWidth: true
    implicitHeight: 26
    hoverEnabled: true

    Rectangle {
        anchors.fill: parent
        radius: 6
        color: Appearance.hover
        visible: button.containsMouse
    }
    Text {
        anchors.verticalCenter: parent.verticalCenter
        x: 6
        width: parent.width - 12
        text: button.text
        color: Appearance.foreground
        font.pixelSize: 13
        elide: Text.ElideRight
    }
}
