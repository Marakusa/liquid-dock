// SPDX-License-Identifier: GPL-2.0-or-later
// Status icons on the right: updates, TideDrop, Bluetooth, audio, network and the Control Center.
import QtQuick
import QtQuick.Layouts

RowLayout {
    id: status

    required property Item bar

    spacing: 0

    UpdatesButton {
        Layout.fillHeight: true
        bar: status.bar
    }
    TideDropButton {
        Layout.fillHeight: true
        bar: status.bar
    }
    BluetoothButton {
        Layout.fillHeight: true
        bar: status.bar
    }
    SoundButton {
        Layout.fillHeight: true
        bar: status.bar
    }
    NetworkButton {
        Layout.fillHeight: true
        bar: status.bar
    }
    ControlCenterButton {
        Layout.fillHeight: true
        bar: status.bar
    }
}
