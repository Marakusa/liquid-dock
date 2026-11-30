// One icon slot in the dock: the icon (magnified and bouncing), its running dot and a name tooltip.
import QtQuick
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami

Item {
    id: root

    required property Item dock      // the Dock's content item (sizes, magnification)
    property int slot                // position in the dock, for magnification
    property var iconSource          // QIcon or icon name
    property string label
    property bool running: false
    property bool demandsAttention: false

    property bool draggable: false   // can be dragged sideways to reorder

    signal activated()
    signal menuRequested(point scenePosition) // where the right-click happened, in window coordinates
    signal dragStarted()
    signal dragMoved(real sceneX)    // pointer x while dragging, in window coordinates
    signal dragFinished()

    readonly property real factor: dock.magnification(slot)
    property real lift: 0 // bounce offset, pixels above the resting position

    width: dock.iconSize * factor
    height: dock.iconSize

    // While dragging, the icon follows the pointer even as its slot moves under it. The parent
    // is the dock's Row, which sits in window coordinates, so this is the slot's centre there.
    readonly property bool dragging: dragHandler.active
    readonly property real slotCenter: parent ? parent.x + x + width / 2 : 0
    property real dragSceneX: 0
    property real grabDelta: 0       // pointer distance from the slot centre when the drag began
    property real dragOffset: dragging ? dragSceneX - slotCenter - grabDelta : 0
    Behavior on dragOffset {
        enabled: !root.dragging
        NumberAnimation { duration: 160; easing.type: Easing.OutCubic }
    }
    z: dragging ? 1 : 0

    // macOS-style bounce: hops that rise fast and slow at the top, then drop with
    // gravity-like acceleration.
    function bounce(hops) {
        bounceAnimation.loops = hops;
        lift = 0;
        bounceAnimation.restart();
    }

    SequentialAnimation {
        id: bounceAnimation
        NumberAnimation {
            target: root; property: "lift"
            to: root.dock.bounceHeight; duration: 260; easing.type: Easing.OutQuad
        }
        NumberAnimation {
            target: root; property: "lift"
            to: 0; duration: 260; easing.type: Easing.InQuad
        }
    }

    // An app asking for attention bounces, like on macOS.
    onDemandsAttentionChanged: if (demandsAttention) bounce(3)

    Item {
        id: iconBox
        // Rendered once at the largest size and scaled down, so magnification stays sharp
        // without re-rendering the icon every frame.
        width: root.dock.iconSize * root.dock.maxScale
        height: width
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.horizontalCenterOffset: root.dragOffset
        anchors.bottom: parent.bottom
        anchors.bottomMargin: root.lift
        transformOrigin: Item.Bottom
        scale: root.factor / root.dock.maxScale

        Kirigami.Icon {
            anchors.fill: parent
            source: root.iconSource
            smooth: true
        }

        HoverHandler {
            id: iconHover
        }
        // A click; dragging past the threshold cancels it, so a drag never launches the app.
        TapHandler {
            onTapped: root.activated()
        }
        DragHandler {
            id: dragHandler
            enabled: root.draggable
            target: null
            yAxis.enabled: false
            onActiveChanged: {
                if (active) {
                    root.dragSceneX = centroid.scenePosition.x;
                    root.grabDelta = centroid.scenePressPosition.x - root.slotCenter;
                    root.dragStarted();
                } else {
                    root.dragFinished();
                }
            }
            onCentroidChanged: {
                if (active) {
                    root.dragSceneX = centroid.scenePosition.x;
                    root.dragMoved(root.dragSceneX);
                }
            }
        }
        TapHandler {
            acceptedButtons: Qt.RightButton
            onTapped: (eventPoint) => root.menuRequested(eventPoint.scenePosition)
        }
    }

    // App name above the icon while hovered.
    QQC2.ToolTip {
        parent: iconBox
        popupType: QQC2.Popup.Window
        visible: iconHover.hovered && root.label.length > 0 && !root.dock.menuOpen && root.dock.dragRow < 0
        text: root.label
        delay: 0
        x: (iconBox.width - implicitWidth) / 2
        y: -implicitHeight - 10 / iconBox.scale
    }

    // Running indicator: a small dot in the glass below the icon. It stays put while the icon
    // magnifies or bounces.
    Rectangle {
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.top: parent.bottom
        anchors.topMargin: Math.round((root.dock.padding - height) / 2)
        width: 5
        height: 5
        radius: 2.5
        color: Qt.rgba(1, 1, 1, 0.8)
        opacity: root.running ? 1 : 0
        Behavior on opacity {
            NumberAnimation { duration: 200 }
        }
    }
}
