// SPDX-License-Identifier: GPL-2.0-or-later
// A small grey heading above a group of rows ("Known Networks", "Output"), on the text column.
import QtQuick
import QtQuick.Layouts
import org.kde.liquidshell

Text {
    Layout.fillWidth: true
    Layout.leftMargin: 30
    Layout.rightMargin: 8
    Layout.topMargin: 6
    Layout.bottomMargin: 3
    color: Appearance.secondary
    font.pixelSize: 12
    font.weight: Font.DemiBold
    elide: Text.ElideRight
}
