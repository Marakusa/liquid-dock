// SPDX-License-Identifier: GPL-2.0-or-later
// A small grey heading above a group of rows ("Known Networks", "Output").
import QtQuick
import QtQuick.Layouts
import org.kde.liquidshell

Text {
    Layout.fillWidth: true
    Layout.leftMargin: 6
    Layout.topMargin: 6
    Layout.bottomMargin: 2
    color: Appearance.secondary
    font.pixelSize: 11
    font.bold: true
    elide: Text.ElideRight
}
