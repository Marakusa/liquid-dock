// SPDX-License-Identifier: GPL-2.0-or-later
// The system updates icon, shown whenever cachy-update (arch-update) is installed, with a dot
// while it has found updates. Its popup lists the packages, with an Update Now button that starts
// them in Liquid Settings' Software Update page (or runs arch-update in a terminal without it),
// or says the system is up to date.
import QtQuick
import QtQuick.Layouts
import org.kde.liquidshell

BarButton {
    id: updatesButton

    required property Item bar

    visible: updates.installed
    highlighted: popup.visible
    onClicked: popup.toggle()

    UpdatesSource {
        id: updates
    }

    BarIcon {
        id: icon
        anchors.centerIn: parent
        name: "updates"
        tint: updatesButton.bar.barColor
    }
    // Updates are waiting.
    Rectangle {
        visible: updates.count > 0
        x: icon.x + icon.width - width / 2 - 1
        y: icon.y - 2
        width: 7
        height: 7
        radius: 3.5
        color: Appearance.accent
        border.width: 1
        border.color: Qt.rgba(0, 0, 0, 0.35)
    }

    Popup {
        id: popup
        anchorItem: updatesButton
        contentWidth: 320

        PopupHeader {
            text: (SystemInfo.distroName || "System") + " Updates"
        }
        Text {
            Layout.fillWidth: true
            Layout.leftMargin: 6
            Layout.bottomMargin: 4
            text: updates.checking ? "Checking for updates…"
                : updates.count === 1 ? "1 update available"
                : updates.count > 1 ? updates.count + " updates available"
                : "Your system is up to date"
            color: Appearance.secondary
            font.pixelSize: 12
        }
        Text {
            Layout.fillWidth: true
            Layout.leftMargin: 6
            Layout.bottomMargin: 4
            visible: updates.count === 0 && !updates.checking && !isNaN(updates.lastChecked)
            text: "Last checked " + Qt.formatDateTime(updates.lastChecked,
                updates.lastChecked.toDateString() === new Date().toDateString()
                    ? "'today at' " + Qt.locale().timeFormat(Locale.ShortFormat)
                    : Qt.locale().dateTimeFormat(Locale.ShortFormat))
            color: Appearance.tertiary
            font.pixelSize: 11
        }

        ListView {
            visible: updates.count > 0
            Layout.fillWidth: true
            Layout.preferredHeight: Math.min(contentHeight, 220)
            Layout.leftMargin: 6
            Layout.rightMargin: 6
            clip: true
            model: updates.packages
            boundsBehavior: Flickable.StopAtBounds
            delegate: Text {
                required property string modelData
                width: ListView.view.width
                height: 20
                verticalAlignment: Text.AlignVCenter
                // "name old -> new"
                text: modelData
                color: Appearance.foreground
                font.pixelSize: 12
                font.family: "monospace"
                elide: Text.ElideRight
            }
        }

        PopupSeparator {}
        PopupButton {
            visible: updates.count > 0
            text: "Update Now…"
            onClicked: {
                popup.visible = false;
                updates.update();
            }
        }
        PopupButton {
            text: updates.checking ? "Checking…" : "Check for Updates"
            enabled: !updates.checking
            opacity: enabled ? 1 : 0.5
            onClicked: updates.check()
        }
    }
}
