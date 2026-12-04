// SPDX-License-Identifier: GPL-2.0-or-later
// A clickable row in a popup, macOS menu style. Two looks:
// - with a badge (showBadge, the default): a round 32 px icon badge (blue when active), a title
//   and an optional subtitle, and at the right a lock, a checkmark or whatever children it has.
// - a menu item (showBadge: false): a checkmark in the leading gutter, a title and optional
//   subtitle on the text column, and at the right a shortcut ("⌘Q") or a chevron for a submenu
//   (turned down while it's expanded).
import QtQuick
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.liquidshell

MouseArea {
    id: row

    property string text
    property string subtitle
    // One of the bar's own symbols (icons/*.svg), or else a theme icon name.
    property string symbol
    property string iconName
    property bool active: false
    property bool checked: false
    property bool secure: false
    property bool showBadge: true
    property bool busy: false
    // Menu items: a shortcut at the right, or a submenu chevron; indent for nested items.
    property string shortcut
    property bool submenu: false
    property bool expanded: false
    property int indent: 0

    Layout.fillWidth: true
    implicitHeight: showBadge ? 44 : (subtitle !== "" ? 38 : 28)
    hoverEnabled: true

    Rectangle {
        anchors.fill: parent
        radius: 8
        color: Appearance.hover
        visible: row.containsMouse && row.enabled
    }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 8 + row.indent
        anchors.rightMargin: 10
        spacing: 0

        // Menu items: the checkmark gutter.
        Item {
            visible: !row.showBadge
            implicitWidth: 22
            implicitHeight: 16
            BarIcon {
                visible: row.checked
                anchors.verticalCenter: parent.verticalCenter
                x: -1
                name: "check"
                width: 15
                height: 15
                sourceSize: Qt.size(15 * Screen.devicePixelRatio, 15 * Screen.devicePixelRatio)
            }
        }

        Rectangle {
            visible: row.showBadge
            Layout.rightMargin: 10
            implicitWidth: 32
            implicitHeight: 32
            radius: 16
            color: row.active ? Appearance.accent : Appearance.control
            Behavior on color { ColorAnimation { duration: 150 } }

            BarIcon {
                visible: row.symbol !== ""
                anchors.centerIn: parent
                name: row.symbol
                tint: row.active ? "white" : Appearance.foreground
                width: 18
                height: 18
            }
            Kirigami.Icon {
                visible: row.symbol === "" && row.iconName !== ""
                anchors.centerIn: parent
                width: 18
                height: 18
                source: row.iconName
                isMask: true
                color: row.active ? "white" : Appearance.foreground
            }
            // Pulses while connecting.
            Rectangle {
                anchors.fill: parent
                radius: width / 2
                color: "transparent"
                border.width: 2
                border.color: Appearance.secondary
                visible: row.busy
                opacity: 0.8
                SequentialAnimation on opacity {
                    running: row.busy
                    loops: Animation.Infinite
                    NumberAnimation { to: 0.15; duration: 500 }
                    NumberAnimation { to: 0.8; duration: 500 }
                }
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            Layout.alignment: Qt.AlignVCenter
            spacing: 1
            Text {
                Layout.fillWidth: true
                text: row.text
                color: Appearance.foreground
                font.pixelSize: 14
                font.weight: row.showBadge ? Font.Medium : Font.Normal
                elide: Text.ElideRight
            }
            Text {
                Layout.fillWidth: true
                visible: row.subtitle !== ""
                text: row.subtitle
                color: Appearance.secondary
                font.pixelSize: 12
                elide: Text.ElideRight
            }
        }

        BarIcon {
            visible: row.secure
            Layout.leftMargin: 8
            Layout.preferredWidth: 13
            Layout.preferredHeight: 13
            name: "lock"
            opacity: 0.55
            width: 13
            height: 13
            sourceSize: Qt.size(13 * Screen.devicePixelRatio, 13 * Screen.devicePixelRatio)
        }
        BarIcon {
            visible: row.showBadge && row.checked
            Layout.leftMargin: 8
            Layout.preferredWidth: 15
            Layout.preferredHeight: 15
            name: "check"
            width: 15
            height: 15
            sourceSize: Qt.size(15 * Screen.devicePixelRatio, 15 * Screen.devicePixelRatio)
        }
        Text {
            visible: row.shortcut !== "" && !row.submenu
            Layout.leftMargin: 8
            text: row.shortcut
            color: Appearance.tertiary
            font.pixelSize: 13
        }
        BarIcon {
            visible: row.submenu
            Layout.leftMargin: 8
            Layout.preferredWidth: 15
            Layout.preferredHeight: 15
            name: "chevron"
            width: 15
            height: 15
            sourceSize: Qt.size(15 * Screen.devicePixelRatio, 15 * Screen.devicePixelRatio)
            opacity: 0.8
            rotation: row.expanded ? 90 : 0
            Behavior on rotation { NumberAnimation { duration: 150; easing.type: Easing.OutCubic } }
        }
    }
}
