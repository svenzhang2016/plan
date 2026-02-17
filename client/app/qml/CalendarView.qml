import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root
    property int dayStartMs: 0
    property string newEventTitle: ""
    property int newEventHour: 9
    property int newEventMinute: 0

    ColumnLayout {
        anchors.fill: parent
        spacing: 12

        RowLayout {
            Layout.fillWidth: true
            spacing: 12
            Button {
                text: "Today"
                onClicked: {
                    var now = new Date()
                    var start = new Date(now.getFullYear(), now.getMonth(), now.getDate()).getTime()
                    root.dayStartMs = start
                    calendarEventModel.loadDay(start)
                }
            }
            Label {
                text: root.dayStartMs > 0 ? new Date(root.dayStartMs).toLocaleDateString() : ""
                color: "#f5f6fb"
                font.pixelSize: 16
                Layout.alignment: Qt.AlignVCenter
            }
            TextField {
                placeholderText: "New event"
                Layout.fillWidth: true
                text: root.newEventTitle
                onTextChanged: root.newEventTitle = text
            }
            SpinBox {
                from: 0
                to: 23
                value: root.newEventHour
                onValueChanged: root.newEventHour = value
                editable: true
                Layout.preferredWidth: 70
            }
            Label {
                text: ":"
                color: "#9aa2b2"
                Layout.alignment: Qt.AlignVCenter
            }
            SpinBox {
                from: 0
                to: 59
                value: root.newEventMinute
                onValueChanged: root.newEventMinute = value
                editable: true
                Layout.preferredWidth: 70
            }
            Button {
                text: "Add"
                onClicked: {
                    if (root.newEventTitle.length === 0) {
                        return
                    }
                    var startDate = new Date(root.dayStartMs)
                    startDate.setHours(root.newEventHour)
                    startDate.setMinutes(root.newEventMinute)
                    startDate.setSeconds(0)
                    startDate.setMilliseconds(0)
                    var endDate = new Date(startDate.getTime() + 60 * 60 * 1000)
                    calendarEventModel.addEvent(root.newEventTitle, startDate.getTime(), endDate.getTime(), false)
                    root.newEventTitle = ""
                }
            }
        }

        ListView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            model: calendarEventModel
            spacing: 10
            clip: true

            delegate: Rectangle {
                width: ListView.view.width - 24
                height: 52
                radius: 10
                color: "#1c1f2a"
                border.color: "#2f3444"
                border.width: 1
                x: 12

                RowLayout {
                    anchors.fill: parent
                    anchors.margins: 10
                    spacing: 8
                    ColumnLayout {
                        Layout.fillWidth: true
                        Text {
                            text: model.title
                            color: "#f5f6fb"
                            font.pixelSize: 16
                            elide: Text.ElideRight
                        }
                        Text {
                            text: new Date(model.startAt).toLocaleTimeString() + " - " + new Date(model.endAt).toLocaleTimeString()
                            color: "#9aa2b2"
                            font.pixelSize: 12
                        }
                    }
                    Label {
                        visible: model.allDay === 1
                        text: "All day"
                        color: "#9aa2b2"
                    }
                    Button {
                        text: "Edit"
                        onClicked: {
                            editDialog.eventId = model.id
                            editDialog.eventTitle = model.title
                            editDialog.startAt = model.startAt
                            editDialog.endAt = model.endAt
                            editDialog.allDay = model.allDay === 1
                            editDialog.open()
                        }
                    }
                    Button {
                        text: "Delete"
                        onClicked: calendarEventModel.deleteEvent(model.id)
                    }
                }
            }

            Rectangle {
                anchors.centerIn: parent
                width: parent.width * 0.6
                height: 120
                radius: 12
                color: "#151823"
                border.color: "#2b3040"
                border.width: 1
                visible: calendarEventModel.rowCount === 0
                Column {
                    anchors.centerIn: parent
                    spacing: 6
                    Text {
                        text: "No events"
                        color: "#f5f6fb"
                        font.pixelSize: 18
                    }
                    Text {
                        text: "Sync to load events"
                        color: "#9aa2b2"
                        font.pixelSize: 12
                    }
                }
            }
        }
    }

    Component.onCompleted: {
        var now = new Date()
        var start = new Date(now.getFullYear(), now.getMonth(), now.getDate()).getTime()
        root.dayStartMs = start
        calendarEventModel.loadDay(start)
    }

    Dialog {
        id: editDialog
        modal: true
        property string eventId: ""
        property string eventTitle: ""
        property int startAt: 0
        property int endAt: 0
        property bool allDay: false

        title: "Edit Event"
        standardButtons: Dialog.Ok | Dialog.Cancel

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 16
            spacing: 10

            TextField {
                id: editTitle
                text: editDialog.eventTitle
                placeholderText: "Title"
                Layout.fillWidth: true
            }
            CheckBox {
                id: editAllDay
                text: "All day"
                checked: editDialog.allDay
            }
        }

        onAccepted: {
            var startAt = editDialog.startAt
            var endAt = editDialog.endAt
            calendarEventModel.updateEvent(editDialog.eventId, editTitle.text, startAt, endAt, editAllDay.checked)
        }
    }
}
