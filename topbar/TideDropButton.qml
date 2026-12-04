// SPDX-License-Identifier: GPL-2.0-or-later
// TideDrop: a clipboard shared with your other devices (end-to-end encrypted, through your own
// server), and files sent to them on purpose. Shown when tidedropd is installed. The droplet
// dims while paused or offline and gets a dot while something arrives; files dropped on it are
// sent. Its popup: the Sync switch, recent items (click to copy), transfers, your devices with
// Add Device (a QR code for the iPhone) and Remove, and TideDrop Settings.
import QtQuick
import QtQuick.Dialogs
import QtQuick.Layouts
import org.kde.prison as Prison
import org.kde.liquidshell

BarButton {
    id: td

    required property Item bar

    // The device whose Remove row is showing, and the one being removed.
    property string confirmRemove: ""
    property string removing: ""
    property string removeError: ""
    property string pairingLink: ""
    property bool showAddDevice: false

    visible: source.installed
    highlighted: popup.visible || drop.containsDrag
    onClicked: popup.toggle()

    TideDropSource {
        id: source
        onPairingLinkReady: link => td.pairingLink = link
        onRemoveFinished: (id, error) => {
            td.removing = "";
            td.confirmRemove = "";
            td.removeError = error;
        }
    }

    BarIcon {
        id: icon
        anchors.centerIn: parent
        name: source.configured && !source.paused ? "tidedrop" : "tidedrop-off"
        tint: td.bar.barColor
        opacity: source.configured && source.online && !source.paused ? 1 : 0.6
    }
    // Something is arriving.
    Rectangle {
        visible: source.receiving
        x: icon.x + icon.width - width / 2 - 1
        y: icon.y - 2
        width: 7
        height: 7
        radius: 3.5
        color: Appearance.accent
        border.width: 1
        border.color: Qt.rgba(0, 0, 0, 0.35)
    }

    // Files dropped on the droplet are sent.
    DropArea {
        id: drop
        anchors.fill: parent
        enabled: source.configured
        keys: ["text/uri-list"]
        onDropped: event => {
            source.sendFiles(event.urls);
            event.accept(Qt.CopyAction);
        }
    }

    FileDialog {
        id: fileDialog
        title: "Send Files with TideDrop"
        fileMode: FileDialog.OpenFiles
        onAccepted: source.sendFiles(selectedFiles)
    }

    function ago(ms) {
        const s = Math.max(0, (Date.now() - ms) / 1000);
        if (s < 60) return "just now";
        if (s < 3600) return Math.floor(s / 60) + " min ago";
        if (s < 86400) return Math.floor(s / 3600) + " h ago";
        return Qt.formatDate(new Date(ms), Locale.ShortFormat);
    }

    function deviceIcon(name) {
        return /iphone|ipad|phone|android|pixel|galaxy/i.test(name) ? "smartphone" : "computer";
    }

    Popup {
        id: popup
        anchorItem: td
        contentWidth: 320
        onVisibleChanged: {
            if (!visible) {
                td.confirmRemove = "";
                td.removeError = "";
                td.showAddDevice = false;
                td.pairingLink = "";
            }
        }

        PopupHeader {
            text: "TideDrop"
            switchVisible: source.configured
            checked: !source.paused
            onToggled: checked => source.setPaused(!checked)
        }
        Text {
            Layout.fillWidth: true
            Layout.leftMargin: 30
            Layout.rightMargin: 8
            Layout.bottomMargin: 4
            visible: text !== ""
            text: !source.running ? "Starting…"
                : !source.configured ? "Share your clipboard and send files between your devices, end-to-end encrypted."
                : source.paused ? "Clipboard sync is paused. Files can still be sent."
                : source.online ? "" : source.statusText
            wrapMode: Text.Wrap
            color: Appearance.secondary
            font.pixelSize: 12
        }

        // ---- not set up
        PopupButton {
            visible: source.running && !source.configured
            text: "Set Up…"
            onClicked: {
                popup.visible = false;
                source.openSettings();
            }
        }

        // ---- transfers
        PopupSection {
            text: "Transfers"
            visible: source.transfers.length > 0
        }
        Repeater {
            model: source.transfers
            delegate: PopupRow {
                required property var modelData
                text: modelData.name
                subtitle: (modelData.upload ? "Sending" : "Receiving") + " · "
                    + (modelData.size > 0 ? Math.round(100 * modelData.done / modelData.size) : 0) + " % · click to cancel"
                symbol: "tidedrop"
                active: true
                busy: true
                onClicked: source.cancelTransfer(modelData.id)
            }
        }

        // ---- recent
        PopupSection {
            text: "Recent"
            visible: source.configured && source.recent.length > 0
        }
        Repeater {
            model: source.configured ? source.recent.slice(0, 6) : []
            delegate: PopupRow {
                required property var modelData
                text: modelData.type === "image" ? "Image" : modelData.text.replace(/\s+/g, " ")
                subtitle: (modelData.incoming ? "From " + modelData.from : "Copied here") + " · " + td.ago(modelData.time)
                    + (modelData.type === "file" ? " · click to open" : "")
                iconName: modelData.type === "image" ? "image-x-generic" : modelData.type === "file" ? "document-open" : "edit-paste"
                onClicked: {
                    if (modelData.type === "file") {
                        source.openFile(modelData.path);
                    } else {
                        source.copy(modelData.id);
                    }
                    popup.visible = false;
                }

                // Image thumbnails at the right.
                Image {
                    visible: modelData.type === "image"
                    anchors.right: parent.right
                    anchors.rightMargin: 8
                    anchors.verticalCenter: parent.verticalCenter
                    height: 28
                    width: Math.min(56, sourceSize.width * 28 / Math.max(1, sourceSize.height))
                    fillMode: Image.PreserveAspectFit
                    source: modelData.thumbnail || ""
                }
            }
        }

        // ---- devices
        PopupSection {
            text: "Devices"
            visible: source.configured
        }
        Repeater {
            model: source.configured ? source.devices : []
            delegate: ColumnLayout {
                required property var modelData
                Layout.fillWidth: true
                spacing: 0

                PopupRow {
                    text: modelData.name
                    subtitle: modelData.self ? "This device" : modelData.online ? "Online" : "Last seen " + td.ago(modelData.lastSeen)
                    iconName: td.deviceIcon(modelData.name)
                    active: modelData.online
                    busy: td.removing === modelData.id
                    onClicked: {
                        if (!modelData.self) {
                            td.confirmRemove = td.confirmRemove === modelData.id ? "" : modelData.id;
                            td.removeError = "";
                        }
                    }
                }
                PopupButton {
                    visible: td.confirmRemove === modelData.id && td.removing === ""
                    Layout.leftMargin: 20 // under the device name
                    text: "Remove “" + modelData.name + "” (switches to a new key)"
                    onClicked: {
                        td.removing = modelData.id;
                        source.removeDevice(modelData.id);
                    }
                }
            }
        }
        Text {
            Layout.fillWidth: true
            Layout.leftMargin: 30
            Layout.rightMargin: 8
            visible: td.removeError !== ""
            text: td.removeError
            wrapMode: Text.Wrap
            color: Appearance.secondary
            font.pixelSize: 11
        }
        PopupRow {
            visible: source.configured
            text: "Add Device…"
            iconName: "list-add"
            onClicked: {
                td.showAddDevice = !td.showAddDevice;
                if (td.showAddDevice) {
                    source.requestPairingLink();
                }
            }
        }

        // The pairing QR code. Anyone with it can read what your devices share.
        ColumnLayout {
            visible: td.showAddDevice && td.pairingLink !== ""
            Layout.fillWidth: true
            Layout.leftMargin: 30
            Layout.rightMargin: 8
            Layout.topMargin: 4
            spacing: 6

            Text {
                Layout.fillWidth: true
                text: "On your iPhone, scan this with the Camera. On a computer, paste the link into TideDrop's setup. Only use it on your own devices."
                wrapMode: Text.Wrap
                color: Appearance.secondary
                font.pixelSize: 11
            }
            Rectangle {
                Layout.alignment: Qt.AlignHCenter
                implicitWidth: 184
                implicitHeight: 184
                radius: 14
                color: "white"
                Prison.Barcode {
                    anchors.fill: parent
                    anchors.margins: 12
                    barcodeType: Prison.Barcode.QRCode
                    content: td.pairingLink
                }
            }
            PopupButton {
                Layout.leftMargin: -30 // the column is already on the text column
                text: "Copy Link"
                onClicked: source.copyPairingLink(td.pairingLink)
            }
        }

        PopupSeparator {}
        PopupButton {
            visible: source.configured
            text: "Send Files…"
            onClicked: {
                popup.visible = false;
                fileDialog.open();
            }
        }
        PopupButton {
            visible: source.configured && source.recent.length > 0
            text: "Clear Recent"
            onClicked: source.clearRecent()
        }
        PopupButton {
            text: "TideDrop Settings…"
            onClicked: {
                popup.visible = false;
                source.openSettings();
            }
        }
    }
}
