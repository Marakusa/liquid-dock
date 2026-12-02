// SPDX-License-Identifier: GPL-2.0-or-later
// A macOS Control Center style slider: a thick rounded track that fills white, with a symbol at
// its left end. Clicking the symbol emits symbolClicked (e.g. to mute).
import QtQuick
import QtQuick.Layouts
import QtQuick.Templates as T
import org.kde.liquidshell

T.Slider {
    id: slider

    property string symbol
    signal symbolClicked()

    Layout.fillWidth: true
    implicitWidth: 260
    implicitHeight: 24
    from: 0
    to: 1

    readonly property real fillWidth: height + visualPosition * (width - height)

    background: Rectangle {
        width: slider.availableWidth
        height: slider.availableHeight
        radius: height / 2
        color: Appearance.control

        Rectangle {
            width: slider.fillWidth
            height: parent.height
            radius: height / 2
            color: Qt.rgba(1, 1, 1, 0.92)
        }

        BarIcon {
            anchors.verticalCenter: parent.verticalCenter
            x: 4
            name: slider.symbol
            width: 16
            height: 16
            sourceSize: Qt.size(16 * Screen.devicePixelRatio, 16 * Screen.devicePixelRatio)
            // Dark over the white fill.
            tint: slider.fillWidth > 22 ? Qt.rgba(0, 0, 0, 0.6) : Appearance.foreground

            MouseArea {
                anchors.fill: parent
                anchors.margins: -3
                onClicked: slider.symbolClicked()
            }
        }
    }

    handle: Rectangle {
        x: slider.fillWidth - width
        y: 0
        width: slider.height
        height: slider.height
        radius: width / 2
        color: Appearance.foreground
        border.width: 0.5
        border.color: Qt.rgba(0, 0, 0, 0.25)
    }
}
