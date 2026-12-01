import QtQuick
import WayCrate.SessionLock

WlSessionLock {
    id: lockMain
    WlSessionLockSurface {
        id: surface
        LockScreen {
            anchors.fill: parent
            screen: surface.screen
        }
    }
}
