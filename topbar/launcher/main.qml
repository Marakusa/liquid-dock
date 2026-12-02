// SPDX-License-Identifier: GPL-2.0-or-later
// An invisible widget that the top bar adds to itself. It says it's the application launcher, so
// Plasma activates it when Meta (or Alt+F1) is pressed; the bar opens its logo menu then. Plasma
// checks a panel's widgets before the panel itself, and activating the panel itself would
// instead give it keyboard focus (to navigate its widgets), which closes the menu.
import QtQuick
import org.kde.plasma.plasmoid

PlasmoidItem {
    // Shown inline (never in a popup) and empty, so activation changes nothing on screen.
    preferredRepresentation: fullRepresentation
    fullRepresentation: Item {}
}
