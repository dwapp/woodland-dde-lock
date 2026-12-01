import QtQuick
import WoodlandDdeLock
import QtQuick.Controls
import QtQuick.Layouts

ColumnLayout {
    id: root
    signal closed()
    spacing: 10

    Button {
        objectName: "powerShutdown"
        text: qsTr("Shut down")
        enabled: PowerBackend.canShutdown
        onClicked: PowerBackend.request(PowerBackend.Shutdown)
    }
    Button {
        text: qsTr("Restart")
        enabled: PowerBackend.canReboot
        onClicked: PowerBackend.request(PowerBackend.Reboot)
    }
    Button {
        text: qsTr("Suspend")
        enabled: PowerBackend.canSuspend
        onClicked: PowerBackend.request(PowerBackend.Suspend)
    }
    Button {
        text: qsTr("Hibernate")
        enabled: PowerBackend.canHibernate
        onClicked: PowerBackend.request(PowerBackend.Hibernate)
    }
    Button {
        text: qsTr("Log out")
        enabled: PowerBackend.canLogout
        onClicked: PowerBackend.request(PowerBackend.Logout)
    }
    Button {
        text: qsTr("Back")
        flat: true
        onClicked: root.closed()
    }
}
