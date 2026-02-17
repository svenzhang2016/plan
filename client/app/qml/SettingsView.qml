import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 20
        spacing: 16

        Text {
            text: "Connection"
            color: "#f5f6fb"
            font.pixelSize: 18
        }

        GridLayout {
            columns: 2
            columnSpacing: 12
            rowSpacing: 10
            Layout.fillWidth: true

            Label {
                text: "Server URL"
                color: "#9aa2b2"
            }
            TextField {
                id: serverUrlField
                text: syncManager.serverUrl
                placeholderText: "http://localhost:3000"
                Layout.fillWidth: true
            }

            Label {
                text: "Device ID"
                color: "#9aa2b2"
            }
            TextField {
                id: deviceIdField
                text: syncManager.deviceId
                placeholderText: "dev_..."
                Layout.fillWidth: true
            }

            Label {
                text: "Pairing Token"
                color: "#9aa2b2"
            }
            TextField {
                id: tokenField
                text: syncManager.pairingToken
                placeholderText: "pt_..."
                echoMode: TextInput.Password
                Layout.fillWidth: true
            }
        }

        RowLayout {
            spacing: 10
            Button {
                text: "Save"
                onClicked: {
                    syncManager.setCredentials(serverUrlField.text, deviceIdField.text, tokenField.text)
                    settingsModel.saveCredentials(serverUrlField.text, deviceIdField.text, tokenField.text)
                }
            }
            Button {
                text: "Pair Device"
                onClicked: settingsModel.pairDevice(serverUrlField.text)
            }
            Button {
                text: "Test Pull"
                onClicked: syncManager.pull()
            }
            Button {
                text: "Test Push"
                onClicked: syncManager.push()
            }
        }

        Rectangle {
            Layout.fillWidth: true
            height: 1
            color: "#2b3040"
        }

        Text {
            text: settingsModel.statusMessage
            color: settingsModel.statusOk ? "#8bd97c" : "#ff9c9c"
            font.pixelSize: 12
        }
    }

    Connections {
        target: settingsModel
        function onCredentialsPaired(serverUrl, deviceId, pairingToken) {
            serverUrlField.text = serverUrl
            deviceIdField.text = deviceId
            tokenField.text = pairingToken
            syncManager.setCredentials(serverUrl, deviceId, pairingToken)
        }
    }

    Component.onCompleted: settingsModel.loadCredentials()
}
