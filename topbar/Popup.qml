// SPDX-License-Identifier: GPL-2.0-or-later
// A macOS-style popover under a bar button. Plasma's Dialog places it under the button and closes
// it when it loses focus, but draws nothing itself: the liquidglass KWin effect draws the panel
// as frosted glass with squircle corners (asked for through the window title), over KWin's blur.
// Without the effect, a plain rounded panel stands in.
import QtQuick
import QtQuick.Layouts
import org.kde.plasma.core as PlasmaCore
import org.kde.liquidshell

PlasmaCore.Dialog {
    id: popup

    // The button it opens from.
    property Item anchorItem
    property int contentWidth: 300
    default property alias content: column.data

    // Continuous-curvature (squircle) corners as on macOS: a superellipse arc (exponent 3) about
    // 1.5 times as long as a circular corner with the same look, so the edge eases into the curve
    // instead of turning at a point. Higher exponents look boxier, not rounder.
    readonly property int radius: 34
    readonly property real squircle: 3
    readonly property int gap: 6 // between the bar and the panel
    readonly property int padding: 10

    // When it last closed, so the click on its own button that closed it doesn't reopen it.
    property double closedAt: 0

    function toggle() {
        if (visible) {
            visible = false;
        } else if (Date.now() - closedAt > 250) {
            visible = true;
        }
    }

    visualParent: anchorItem
    location: PlasmaCore.Types.TopEdge
    type: PlasmaCore.Dialog.PopupMenu
    flags: Qt.WindowStaysOnTopHint
    hideOnWindowDeactivate: true
    backgroundHints: PlasmaCore.Dialog.NoBackground
    onVisibleChanged: {
        if (!visible) {
            closedAt = Date.now();
        } else {
            Appearance.checkGlass();
        }
    }

    // How the liquidglass effect draws us: more frosted and less lens-like than the dock.
    title: "liquidglass;radius=" + radius + ";squircle=" + squircle + ";bezel=10;refraction=5;aberration=0.03;blur=1.5"
        + ";saturation=1.6;highlight=0.4;insettop=" + gap + ";tint=" + Appearance.glassTint + ";anim=popup"

    mainItem: Item {
        width: popup.contentWidth
        height: panel.height + popup.gap

        Rectangle {
            id: panel
            y: popup.gap
            width: parent.width
            height: column.implicitHeight + 2 * popup.padding
            radius: popup.radius
            // Only when the glass effect isn't there.
            color: Appearance.glassAvailable ? "transparent" : Appearance.fallbackFill
            border.width: Appearance.glassAvailable ? 0 : 1
            border.color: Appearance.separator

            ColumnLayout {
                id: column
                anchors.fill: parent
                anchors.margins: popup.padding
                spacing: 2
            }
        }

        Keys.onEscapePressed: popup.visible = false
    }

    // Held in a property: a Dialog's children have to be items.
    readonly property WindowBlur blur: WindowBlur {
        window: popup
        rect: Qt.rect(0, popup.gap, popup.contentWidth, panel.height)
        radius: popup.radius
        squircle: popup.squircle
    }
}
