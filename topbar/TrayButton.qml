// SPDX-License-Identifier: GPL-2.0-or-later
// Another app's tray icon (StatusNotifierItem), drawn white like the bar's own symbols (or in its
// own colours, see TrayItems.monochrome). As with macOS menu bar extras, clicking opens its menu,
// in a popup like ours; the middle button activates the app (usually shows its window). With
// TrayItems.leftClick "activate" the two buttons swap. Apps without a menu are always activated.
// Which apps appear, and in what order, is up to TrayItems (idle and hidden ones are left out).
import QtQuick
import QtQuick.Layouts
import org.kde.liquidshell

BarButton {
    id: tray

    required property Item bar
    required property TrayItems items
    required property int index
    required property string title
    required property string subtitle
    required property var icon
    required property string status
    required property string service
    required property string menuPath

    highlighted: popup.visible
    acceptedButtons: Qt.LeftButton | Qt.MiddleButton

    function screenPoint() {
        const p = tray.mapToGlobal(tray.width / 2, tray.height);
        return Qt.point(Math.round(p.x), Math.round(p.y));
    }

    onClicked: mouse => {
        const p = screenPoint();
        const opensMenu = (mouse.button === Qt.LeftButton) === (items.leftClick !== "activate");
        if (!opensMenu || menuPath === "") {
            items.activate(index, p.x, p.y);
        } else {
            if (!popup.visible) {
                menu.refresh();
            }
            popup.toggle();
        }
    }
    onWheel: wheel => {
        const horizontal = wheel.angleDelta.x !== 0 && wheel.angleDelta.y === 0;
        items.scroll(index, horizontal ? wheel.angleDelta.x : wheel.angleDelta.y, horizontal);
    }

    TrayIcon {
        anchors.centerIn: parent
        implicitWidth: 16
        implicitHeight: 16
        width: 16
        height: 16
        source: tray.icon
        color: tray.bar.barColor
        monochrome: tray.items.monochrome
    }

    DBusMenuModel {
        id: menu
        serviceName: tray.menuPath !== "" ? tray.service : ""
        objectPath: tray.menuPath
    }

    Popup {
        id: popup
        anchorItem: tray
        contentWidth: 290

        PopupHeader {
            text: tray.title
            subtitle: tray.subtitle
        }
        PopupSeparator {
            visible: menu.entries.length > 0
        }
        Repeater {
            model: menu.entries
            // A separator or a row (a ColumnLayout so their Layout margins still apply).
            delegate: ColumnLayout {
                id: entry
                required property var modelData
                Layout.fillWidth: true
                spacing: 0

                PopupSeparator {
                    visible: entry.modelData.separator
                }
                PopupRow {
                    visible: !entry.modelData.separator
                    text: entry.modelData.label || ""
                    showBadge: false
                    checked: !!entry.modelData.checked
                    shortcut: entry.modelData.shortcut || ""
                    submenu: !!entry.modelData.submenu
                    expanded: !!entry.modelData.expanded
                    indent: (entry.modelData.depth || 0) * 14
                    enabled: entry.modelData.enabled !== false
                    opacity: enabled ? 1 : 0.4
                    onClicked: {
                        if (entry.modelData.submenu) {
                            menu.toggleExpanded(entry.modelData.id);
                        } else {
                            popup.visible = false;
                            menu.activate(entry.modelData.id);
                        }
                    }
                }
            }
        }
    }
}
