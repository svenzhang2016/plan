import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ApplicationWindow {
    id: root
    width: 960
    height: 640
    visible: true
    title: "Plan Client"
    color: "#0f1118"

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

    TabBar {
        id: topTabs
        width: parent.width
        TabButton { text: "Tasks" }
        TabButton { text: "Calendar" }
        TabButton { text: "Gantt" }
        TabButton { text: "Settings" }
    }

    StackLayout {
        anchors.top: topTabs.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        currentIndex: topTabs.currentIndex

        Item {
            ListView {
                anchors.fill: parent
                model: taskModel
                spacing: 12
                clip: true
                delegate: Rectangle {
                    width: ListView.view.width - 32
                    height: 54
                    color: "#1c1f2a"
                    border.color: "#2f3444"
                    border.width: 1
                    radius: 10
                    x: 16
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
                                elide: Text.ElideRight
                                width: parent.width - 20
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

                Rectangle {
                    anchors.centerIn: parent
                    width: parent.width * 0.7
                    height: 120
                    radius: 14
                    color: "#151823"
                    border.color: "#2b3040"
                    border.width: 1
                    visible: taskModel.rowCount === 0
                    Column {
                        anchors.centerIn: parent
                        spacing: 6
                        Text {
                            text: "No tasks yet"
                            color: "#f5f6fb"
                            font.pixelSize: 18
                        }
                        Text {
                            text: "Use Pull to sync tasks from the server"
                            color: "#9aa2b2"
                            font.pixelSize: 12
                        }
                    }
                }
            }
        }

        CalendarView { }

        GanttView { }

        SettingsView { }
    }
}
