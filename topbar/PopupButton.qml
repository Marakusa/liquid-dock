// SPDX-License-Identifier: GPL-2.0-or-later
// A plain menu item at the bottom of a popup ("Sound Settings…"), on the text column, with an
// optional shortcut at the right ("⌘Q").
import QtQuick
import QtQuick.Layouts
import org.kde.liquidshell

MouseArea {
    id: button

    property string text
    property string shortcut

    Layout.fillWidth: true
    implicitHeight: 28
    hoverEnabled: true

    Rectangle {
        anchors.fill: parent
        radius: 8
        color: Appearance.hover
        visible: button.containsMouse && button.enabled
    }
    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 30
        anchors.rightMargin: 10
        spacing: 8

        Text {
            Layout.fillWidth: true
            text: button.text
            color: Appearance.foreground
            font.pixelSize: 14
            elide: Text.ElideRight
        }
        Text {
            visible: button.shortcut !== ""
            text: button.shortcut
            color: Appearance.tertiary
            font.pixelSize: 13
        }
    }
}
