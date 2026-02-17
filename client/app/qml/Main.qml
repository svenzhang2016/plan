import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ApplicationWindow {
    id: root
    width: 960
    height: 640
    visible: true
    title: "Plan Client"

    header: ToolBar {
        RowLayout {
            anchors.fill: parent
            spacing: 12
            Label {
                text: "Plan"
                font.pixelSize: 18
                Layout.alignment: Qt.AlignVCenter
            }
            TextField {
                id: newTaskField
                placeholderText: "Add a task"
                Layout.fillWidth: true
                onAccepted: {
                    taskModel.addTask(text)
                    text = ""
                }
            }
            Button {
                text: "Add"
                onClicked: {
                    taskModel.addTask(newTaskField.text)
                    newTaskField.text = ""
                }
            }
            Item { Layout.fillWidth: true }
            Button {
                text: "Pull"
                onClicked: syncManager.pull()
            }
            Button {
                text: "Push"
                onClicked: syncManager.push()
            }
        }
    }

    ListView {
        anchors.fill: parent
        model: taskModel
        delegate: Rectangle {
            width: ListView.view.width
            height: 54
            color: "#1c1f2a"
            border.color: "#2f3444"
            border.width: 1
            radius: 10
            anchors.leftMargin: 16
            anchors.rightMargin: 16
            anchors.topMargin: 10
            anchors.bottomMargin: 10
            Row {
                anchors.fill: parent
                anchors.margins: 12
                spacing: 10
                Rectangle {
                    width: 10
                    height: 10
                    radius: 5
                    color: model.progress >= 100 ? "#38b000" : "#ffbd00"
                    anchors.verticalCenter: parent.verticalCenter
                }
                Column {
                    spacing: 4
                    Text {
                        text: model.title
                        color: "#f5f6fb"
                        font.pixelSize: 16
                    }
                    Text {
                        text: model.status + " • " + model.progress + "%"
                        color: "#9aa2b2"
                        font.pixelSize: 12
                    }
                }
                Item { width: 1; Layout.fillWidth: true }
                Button {
                    text: "Delete"
                    onClicked: taskModel.deleteTask(model.id)
                }
            }
        }
    }
}
