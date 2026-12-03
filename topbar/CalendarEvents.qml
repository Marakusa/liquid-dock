// SPDX-License-Identifier: GPL-2.0-or-later
// Events under the clock popup's calendar: today's from Google Calendar, or the next few when
// today is free. Comes from LiquidDE's calendar service (the liquid-widgets repo, QML module
// org.kde.liquidcalendar); Clock.qml loads this file with a Loader, so without that module the
// popup simply has no events section.
import QtQuick
import QtQuick.Layouts
import org.kde.liquidshell
import org.kde.liquidcalendar

ColumnLayout {
    id: events

    signal closeRequested

    // For the month grid's dots.
    function hasEvents(day) {
        return calendar.revision >= 0 && calendar.hasEvents(day);
    }

    // Nothing to show: not linked and the "link your calendar" hint is switched off. Clock.qml's
    // Loader follows this (not `visible`, which also reads false while the Loader is hidden).
    readonly property bool shown: calendar.linked || (calendar.configured && calendar.showLinkHint)

    visible: shown
    spacing: 2

    CalendarModel {
        id: calendar
    }

    PopupSeparator {}

    PopupSection {
        visible: calendar.linked
        text: calendar.upcoming ? "Upcoming" : "Today"
    }

    Text {
        Layout.fillWidth: true
        Layout.leftMargin: 6
        Layout.bottomMargin: 4
        visible: calendar.linked && calendar.agenda.length === 0
        text: "No upcoming events"
        color: Appearance.secondary
        font.pixelSize: 12
    }

    Repeater {
        model: calendar.linked ? calendar.agenda : []
        delegate: MouseArea {
            id: row
            required property var modelData

            Layout.fillWidth: true
            implicitHeight: 40
            hoverEnabled: true
            cursorShape: modelData.link !== "" ? Qt.PointingHandCursor : Qt.ArrowCursor
            onClicked: {
                if (modelData.link !== "") {
                    Qt.openUrlExternally(modelData.link);
                    events.closeRequested();
                }
            }

            Rectangle {
                anchors.fill: parent
                radius: 6
                color: Appearance.hover
                visible: row.containsMouse
            }
            Rectangle {
                id: bar
                x: 6
                anchors.verticalCenter: parent.verticalCenter
                width: 3
                height: parent.height - 12
                radius: 1.5
                color: row.modelData.color
            }
            Column {
                anchors.left: bar.right
                anchors.leftMargin: 8
                anchors.right: parent.right
                anchors.rightMargin: 6
                anchors.verticalCenter: parent.verticalCenter
                Text {
                    width: parent.width
                    text: row.modelData.title
                    color: Appearance.foreground
                    font.pixelSize: 13
                    font.bold: true
                    elide: Text.ElideRight
                }
                Text {
                    width: parent.width
                    // Upcoming events say which day: "Tomorrow · 09:00–09:45".
                    text: calendar.upcoming ? row.modelData.day + " · " + row.modelData.time : row.modelData.time
                    color: Appearance.secondary
                    font.pixelSize: 12
                    elide: Text.ElideRight
                }
            }
        }
    }

    PopupButton {
        visible: !calendar.linked
        text: calendar.linking ? "Finish signing in in your browser…" : "Link Google Calendar…"
        onClicked: {
            calendar.openSettings("internet-accounts");
            events.closeRequested();
        }
    }
}
