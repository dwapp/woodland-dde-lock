import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import WoodlandDdeLock

Item {
    id: root
    required property var screen
    readonly property bool interactive: ScreenController.isInteractive(root.screen)

    Rectangle {
        objectName: "background"
        anchors.fill: parent
        color: WallpaperBackend.transparent ? "transparent" : "#111827"
    }
    Image {
        objectName: "wallpaper"
        anchors.fill: parent
        source: WallpaperBackend.source
        visible: !WallpaperBackend.transparent && source.toString() !== ""
        fillMode: Image.PreserveAspectCrop
        asynchronous: true
    }
    LockView {
        anchors.fill: parent
        interactive: root.interactive
    }
}
