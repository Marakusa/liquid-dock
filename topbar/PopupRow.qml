// SPDX-License-Identifier: GPL-2.0-or-later
// A clickable row in a popup: a round icon badge (blue when active), a title, an optional
// subtitle and, at the right, a checkmark, a lock or whatever `trailing` holds.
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

    Layout.fillWidth: true
    implicitHeight: showBadge ? 38 : 26
    hoverEnabled: true

    Rectangle {
        anchors.fill: parent
        radius: 6
        color: Appearance.hover
        visible: row.containsMouse
    }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 6
        anchors.rightMargin: 8
        spacing: 9

        Rectangle {
            visible: row.showBadge
            implicitWidth: 26
            implicitHeight: 26
            radius: 13
            color: row.active ? Appearance.accent : Appearance.control

            BarIcon {
                visible: row.symbol !== ""
                anchors.centerIn: parent
                name: row.symbol
                tint: row.active ? "white" : Appearance.foreground
                width: 15
                height: 15
                sourceSize: Qt.size(15 * Screen.devicePixelRatio, 15 * Screen.devicePixelRatio)
            }
            Kirigami.Icon {
                visible: row.symbol === "" && row.iconName !== ""
                anchors.centerIn: parent
                width: 16
                height: 16
                source: row.iconName
                isMask: true
                color: row.active ? "white" : Appearance.foreground
            }
            // Spins while connecting.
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
            spacing: 0
            Text {
                Layout.fillWidth: true
                text: row.text
                color: Appearance.foreground
                font.pixelSize: 13
                elide: Text.ElideRight
            }
            Text {
                Layout.fillWidth: true
                visible: row.subtitle !== ""
                text: row.subtitle
                color: Appearance.secondary
                font.pixelSize: 11
                elide: Text.ElideRight
            }
        }

        BarIcon {
            visible: row.secure
            name: "lock"
            opacity: 0.55
            width: 13
            height: 13
            sourceSize: Qt.size(13 * Screen.devicePixelRatio, 13 * Screen.devicePixelRatio)
        }
        BarIcon {
            visible: row.checked
            name: "check"
            width: 15
            height: 15
            sourceSize: Qt.size(15 * Screen.devicePixelRatio, 15 * Screen.devicePixelRatio)
        }
    }
}
