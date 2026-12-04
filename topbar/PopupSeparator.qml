// SPDX-License-Identifier: GPL-2.0-or-later
// A thin line between groups, starting at the text column (after the checkmark gutter) as in
// macOS menus.
import QtQuick
import QtQuick.Layouts
import org.kde.liquidshell

Rectangle {
    Layout.fillWidth: true
    Layout.leftMargin: 30
    Layout.rightMargin: 8
    Layout.topMargin: 6
    Layout.bottomMargin: 6
    implicitHeight: 1
    color: Appearance.separator
}
