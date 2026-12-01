import QtQuick
import WoodlandDdeLock
import QtQuick.Controls
import QtQuick.Layouts

ColumnLayout {
    id: root
    signal closed()
    width: 320

    Label {
        color: "white"
        font.pixelSize: 20
        text: qsTr("Switch user")
    }
    ListView {
        Layout.fillWidth: true
        Layout.preferredHeight: Math.min(contentHeight, 360)
        model: UserBackend
        clip: true
        delegate: Button {
            required property string name
            required property string displayName
            required property bool loggedIn
            width: ListView.view.width
            text: displayName + (loggedIn ? qsTr(" (logged in)") : "")
            onClicked: UserBackend.switchToUser(name)
        }
    }
    Label {
        color: "#fca5a5"
        text: qsTr("User switching requires dde-switchtogreeter and a display manager")
        wrapMode: Text.WordWrap
        Layout.fillWidth: true
    }
    Button {
        text: qsTr("Back")
        flat: true
        onClicked: root.closed()
    }
}
