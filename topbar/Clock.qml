// SPDX-License-Identifier: GPL-2.0-or-later
// The clock: weekday, date and time, like "Tue 1 Dec 14:05", in the user's locale. Clicking it
// opens Notification Center: the notification history, a month calendar and, with LiquidDE's
// calendar service installed, today's (or the next) Google Calendar events.
import QtQuick
import QtQuick.Layouts
import org.kde.notificationmanager as NotificationManager
import org.kde.liquidshell

BarButton {
    id: clock

    required property Item bar
    property date now: new Date()

    highlighted: center.visible
    onClicked: center.toggle()

    Timer {
        // Tick on the minute.
        interval: 1000 * (60 - clock.now.getSeconds())
        running: true
        repeat: false
        onTriggered: {
            clock.now = new Date();
            restart();
        }
    }

    Text {
        anchors.verticalCenter: parent.verticalCenter
        text: clock.now.toLocaleDateString(Qt.locale(), "ddd d MMM") + "  "
            + clock.now.toLocaleTimeString(Qt.locale(), Locale.ShortFormat)
        color: clock.bar.barColor
        font.pixelSize: 13
    }

    // Everything the server has kept: shown and expired notifications, newest first.
    NotificationManager.Notifications {
        id: history
        showExpired: true
        showDismissed: true
        showJobs: false
        showNotifications: true
        groupMode: NotificationManager.Notifications.GroupDisabled
        sortMode: NotificationManager.Notifications.SortByDate
        sortOrder: Qt.DescendingOrder
        blacklistedDesktopEntries: clock.bar.notificationSettings.historyBlacklistedApplications
        blacklistedNotifyRcNames: clock.bar.notificationSettings.historyBlacklistedServices
        urgencies: NotificationManager.Notifications.CriticalUrgency | NotificationManager.Notifications.NormalUrgency
            | (clock.bar.notificationSettings.lowPriorityHistory ? NotificationManager.Notifications.LowUrgency : 0)
    }

    Popup {
        id: center
        anchorItem: clock
        contentWidth: 360
        onVisibleChanged: {
            if (visible) {
                clock.now = new Date();
                calendar.month = new Date(clock.now.getFullYear(), clock.now.getMonth(), 1);
            }
        }

        // --- Notifications ---
        RowLayout {
            Layout.fillWidth: true
            Layout.leftMargin: 6
            Layout.rightMargin: 6
            Text {
                Layout.fillWidth: true
                text: "Notifications"
                color: Appearance.foreground
                font.pixelSize: 13
                font.bold: true
            }
            Text {
                visible: history.count > 0
                text: "Clear All"
                color: clearArea.containsMouse ? Appearance.foreground : Appearance.secondary
                font.pixelSize: 12
                MouseArea {
                    id: clearArea
                    anchors.fill: parent
                    anchors.margins: -4
                    hoverEnabled: true
                    onClicked: {
                        history.clear(NotificationManager.Notifications.ClearExpired);
                        // Notifications still showing aren't expired yet; close those too.
                        for (let i = history.count - 1; i >= 0; i--) {
                            history.close(history.index(i, 0));
                        }
                    }
                }
            }
        }
        Text {
            Layout.fillWidth: true
            Layout.topMargin: 6
            Layout.bottomMargin: 6
            visible: history.count === 0
            horizontalAlignment: Text.AlignHCenter
            text: clock.bar.dndOn ? "Do Not Disturb is on" : "No Notifications"
            color: Appearance.secondary
            font.pixelSize: 12
        }
        ListView {
            Layout.fillWidth: true
            Layout.preferredHeight: Math.min(contentHeight, 340)
            Layout.topMargin: 4
            visible: history.count > 0
            clip: true
            spacing: 8
            model: history
            boundsBehavior: Flickable.StopAtBounds
            delegate: NotificationCard {
                required property int index
                required property var model

                width: ListView.view.width
                summary: model.summary || ""
                body: model.body || ""
                applicationName: model.applicationName || ""
                applicationIconName: model.applicationIconName || ""
                iconName: model.iconName || ""
                image: model.image
                created: model.created
                actionNames: model.actionNames || []
                actionLabels: model.actionLabels || []
                onClicked: {
                    if (model.hasDefaultAction) {
                        history.invokeDefaultAction(history.index(index, 0), NotificationManager.Notifications.Close);
                        center.visible = false;
                    }
                }
                onCloseClicked: history.close(history.index(index, 0))
                onActionClicked: name => history.invokeAction(history.index(index, 0), name, NotificationManager.Notifications.Close)
            }
        }

        PopupSeparator {}

        // --- Calendar ---
        ColumnLayout {
            id: calendar

            property date month: new Date(clock.now.getFullYear(), clock.now.getMonth(), 1)
            readonly property int firstDay: Qt.locale().firstDayOfWeek % 7 // 0 = Sunday
            // Grid start: the first day of the week on or before the 1st.
            readonly property date gridStart: {
                const offset = (month.getDay() - firstDay + 7) % 7;
                return new Date(month.getFullYear(), month.getMonth(), 1 - offset);
            }
            function shift(months) {
                month = new Date(month.getFullYear(), month.getMonth() + months, 1);
            }

            Layout.fillWidth: true
            Layout.leftMargin: 6
            Layout.rightMargin: 6
            spacing: 4

            RowLayout {
                Layout.fillWidth: true
                Text {
                    Layout.fillWidth: true
                    text: calendar.month.toLocaleDateString(Qt.locale(), "MMMM yyyy")
                    color: Appearance.foreground
                    font.pixelSize: 13
                    font.bold: true
                }
                Repeater {
                    model: [{ symbol: "‹", step: -1 }, { symbol: "•", step: 0 }, { symbol: "›", step: 1 }]
                    delegate: MouseArea {
                        required property var modelData
                        implicitWidth: 22
                        implicitHeight: 22
                        hoverEnabled: true
                        onClicked: {
                            if (modelData.step === 0) {
                                calendar.month = new Date(clock.now.getFullYear(), clock.now.getMonth(), 1);
                            } else {
                                calendar.shift(modelData.step);
                            }
                        }
                        Rectangle {
                            anchors.fill: parent
                            radius: 11
                            color: Appearance.hover
                            visible: parent.containsMouse
                        }
                        Text {
                            anchors.centerIn: parent
                            text: modelData.symbol
                            color: Appearance.foreground
                            font.pixelSize: modelData.step === 0 ? 10 : 18
                        }
                    }
                }
            }

            GridLayout {
                Layout.fillWidth: true
                columns: 7
                columnSpacing: 0
                rowSpacing: 2
                uniformCellWidths: true

                Repeater {
                    model: 7
                    delegate: Text {
                        required property int index
                        Layout.fillWidth: true
                        horizontalAlignment: Text.AlignHCenter
                        text: Qt.locale().dayName((calendar.firstDay + index) % 7, Locale.NarrowFormat)
                        color: Appearance.secondary
                        font.pixelSize: 11
                        font.bold: true
                    }
                }
                Repeater {
                    model: 42
                    delegate: Item {
                        required property int index
                        readonly property date day: new Date(calendar.gridStart.getFullYear(), calendar.gridStart.getMonth(), calendar.gridStart.getDate() + index)
                        readonly property bool inMonth: day.getMonth() === calendar.month.getMonth()
                        readonly property bool today: day.toDateString() === clock.now.toDateString()
                        readonly property bool busy: eventsLoader.item ? eventsLoader.item.hasEvents(day) : false

                        Layout.fillWidth: true
                        implicitHeight: 28
                        Rectangle {
                            anchors.centerIn: parent
                            width: 26
                            height: 26
                            radius: 13
                            color: Appearance.accent
                            visible: parent.today
                        }
                        Text {
                            anchors.centerIn: parent
                            text: parent.day.getDate()
                            color: parent.today ? "white" : parent.inMonth ? Appearance.foreground : Appearance.tertiary
                            font.pixelSize: 12
                            font.bold: parent.today
                        }
                        Rectangle {
                            // A dot under days with events.
                            anchors.horizontalCenter: parent.horizontalCenter
                            anchors.bottom: parent.bottom
                            anchors.bottomMargin: 2
                            width: 4
                            height: 4
                            radius: 2
                            color: parent.today ? "white" : Appearance.secondary
                            visible: parent.busy && parent.inMonth
                        }
                    }
                }
            }
        }

        // --- Events (Google Calendar) ---
        // CalendarEvents.qml needs the org.kde.liquidcalendar module from liquid-widgets; without
        // it the Loader fails and this section stays empty.
        Loader {
            id: eventsLoader
            Layout.fillWidth: true
            source: "CalendarEvents.qml"
            visible: status === Loader.Ready && item.shown === true

            Connections {
                target: eventsLoader.item
                ignoreUnknownSignals: true
                function onCloseRequested() {
                    center.visible = false;
                }
            }
        }
    }
}
