import QtQuick
import WoodlandDdeLock
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root
    property bool interactive: true
    property string menu: "none"

    Column {
        anchors.top: parent.top
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.topMargin: Math.max(32, parent.height * 0.10)
        Text {
            id: clock
            anchors.horizontalCenter: parent.horizontalCenter
            color: "white"
            font.pixelSize: 64
            text: Qt.formatTime(new Date(), "hh:mm")
            Timer {
                interval: 1000
                running: true
                repeat: true
                onTriggered: clock.text = Qt.formatTime(new Date(), "hh:mm")
            }
        }
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            color: "#d1d5db"
            font.pixelSize: 18
            text: Qt.formatDate(new Date(), "yyyy-MM-dd dddd")
        }
    }

    ColumnLayout {
        anchors.centerIn: parent
        width: Math.min(360, parent.width - 48)
        spacing: 16
        visible: root.interactive && root.menu === "none"

        Label {
            Layout.alignment: Qt.AlignHCenter
            color: "white"
            font.pixelSize: 24
            text: UserBackend.currentUserName()
        }
        TextField {
            id: passwordInput
            objectName: "passwordInput"
            Layout.fillWidth: true
            echoMode: TextInput.Password
            placeholderText: qsTr("Password")
            enabled: !AuthBackend.busy && !AuthBackend.unavailable
            focus: true
            onAccepted: loginButton.clicked()
        }
        Label {
            Layout.fillWidth: true
            color: "#fca5a5"
            wrapMode: Text.WordWrap
            horizontalAlignment: Text.AlignHCenter
            text: AuthBackend.statusText
            visible: text !== ""
        }
        Button {
            id: loginButton
            objectName: "loginButton"
            Layout.fillWidth: true
            text: AuthBackend.busy ? qsTr("Authenticating…") : qsTr("Unlock")
            enabled: passwordInput.enabled && passwordInput.text !== ""
            onClicked: {
                AuthBackend.submitPassword(passwordInput.text)
                passwordInput.clear()
            }
        }
        RowLayout {
            Layout.alignment: Qt.AlignHCenter
            spacing: 20
            Button {
                text: qsTr("Switch user")
                flat: true
                onClicked: root.menu = "users"
            }
            Button {
                text: qsTr("Power")
                flat: true
                visible: PowerBackend.available
                onClicked: root.menu = "power"
            }
        }
    }

    ShutdownView {
        anchors.centerIn: parent
        visible: root.interactive && root.menu === "power"
        onClosed: root.menu = "none"
    }
    UserList {
        anchors.centerIn: parent
        visible: root.interactive && root.menu === "users"
        onClosed: root.menu = "none"
    }

    Label {
        anchors.centerIn: parent
        visible: !root.interactive
        color: "#d1d5db"
        font.pixelSize: 20
        text: qsTr("Move the pointer here to unlock")
    }
}
