// SPDX-License-Identifier: GPL-2.0-or-later
// A popup's title row, with an optional on/off switch at the right.
import QtQuick
import QtQuick.Layouts
import org.kde.liquidshell

RowLayout {
    id: header

    property string text
    property bool switchVisible: false
    property bool checked: false
    signal toggled(bool checked)

    Layout.fillWidth: true
    Layout.leftMargin: 6
    Layout.rightMargin: 6
    Layout.bottomMargin: 4
    implicitHeight: 28

    Text {
        Layout.fillWidth: true
        text: header.text
        color: Appearance.foreground
        font.pixelSize: 13
        font.bold: true
        elide: Text.ElideRight
    }
    PopupSwitch {
        visible: header.switchVisible
        checked: header.checked
        onToggled: checked => header.toggled(checked)
    }
}
