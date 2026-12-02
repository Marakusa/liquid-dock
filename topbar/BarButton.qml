// SPDX-License-Identifier: GPL-2.0-or-later
// A clickable item in the bar. Like macOS, it shows a rounded highlight while pressed or while
// its menu or popup is open.
import QtQuick
import org.kde.liquidshell

MouseArea {
    id: button

    property bool highlighted: false
    property int horizontalPadding: 8
    default property alias content: holder.data

    // Sized by its first child (an icon or a label), which is centred in it.
    implicitWidth: (holder.children.length > 0 ? holder.children[0].implicitWidth : 0) + 2 * horizontalPadding
    implicitHeight: parent ? parent.height : 24
    hoverEnabled: true
    acceptedButtons: Qt.LeftButton

    Rectangle {
        anchors.fill: parent
        anchors.topMargin: 3
        anchors.bottomMargin: 3
        radius: 6
        color: Appearance.control
        opacity: button.highlighted || button.pressed ? 1 : 0
    }

    Item {
        id: holder
        anchors.fill: parent
        anchors.leftMargin: button.horizontalPadding
        anchors.rightMargin: button.horizontalPadding
    }
}
