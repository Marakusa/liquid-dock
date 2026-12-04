// SPDX-License-Identifier: GPL-2.0-or-later
// A popup's title, as in macOS menu bar menus: the name in bold, an optional grey subtitle under
// it ("48 kHz · AirPods"), and an optional on/off switch at the right.
import QtQuick
import QtQuick.Layouts
import org.kde.liquidshell

RowLayout {
    id: header

    property string text
    property string subtitle
    property bool switchVisible: false
    property bool checked: false
    signal toggled(bool checked)

    Layout.fillWidth: true
    Layout.leftMargin: 8
    Layout.rightMargin: 8
    Layout.topMargin: 2
    Layout.bottomMargin: 2
    Layout.minimumHeight: 40
    spacing: 10

    ColumnLayout {
        Layout.fillWidth: true
        Layout.alignment: Qt.AlignVCenter
        spacing: 1

        Text {
            Layout.fillWidth: true
            text: header.text
            color: Appearance.foreground
            font.pixelSize: 15
            font.weight: Font.DemiBold
            elide: Text.ElideRight
        }
        Text {
            Layout.fillWidth: true
            visible: header.subtitle !== ""
            text: header.subtitle
            color: Appearance.secondary
            font.pixelSize: 12
            elide: Text.ElideRight
        }
    }
    PopupSwitch {
        Layout.alignment: Qt.AlignVCenter
        visible: header.switchVisible
        checked: header.checked
        onToggled: checked => header.toggled(checked)
    }
}
