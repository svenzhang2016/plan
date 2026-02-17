import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root
    property int dayWidth: 40
    property int rowHeight: 36
    property int paddingLeft: 140
    property int timelineDays: 14

    function dayIndexFor(ms) {
        var dayMs = 24 * 60 * 60 * 1000
        return Math.floor((ms - timelineStartMs) / dayMs)
    }

    function clamp(value, minVal, maxVal) {
        return Math.max(minVal, Math.min(maxVal, value))
    }

    property int timelineStartMs: 0

    Component.onCompleted: {
        var now = new Date()
        var start = new Date(now.getFullYear(), now.getMonth(), now.getDate()).getTime()
        timelineStartMs = start
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 8

        RowLayout {
            Layout.fillWidth: true
            spacing: 10
            Button {
                text: "Today"
                onClicked: {
                    var now = new Date()
                    timelineStartMs = new Date(now.getFullYear(), now.getMonth(), now.getDate()).getTime()
                }
            }
            Label {
                text: "Timeline"
                color: "#f5f6fb"
                font.pixelSize: 16
            }
            Item { Layout.fillWidth: true }
            Button {
                text: "Link"
                onClicked: ganttLinkMode.checked = !ganttLinkMode.checked
            }
            CheckBox {
                id: ganttLinkMode
                text: "Dependency mode"
            }
        }

        Flickable {
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            contentWidth: paddingLeft + timelineDays * dayWidth + 40
            contentHeight: taskModel.rowCount * rowHeight + 60

            Rectangle {
                anchors.fill: parent
                color: "#0f1118"
            }

            Row {
                x: paddingLeft
                y: 0
                spacing: 0
                Repeater {
                    model: timelineDays
                    Rectangle {
                        width: dayWidth
                        height: 28
                        color: index % 2 === 0 ? "#151823" : "#131623"
                        border.color: "#1f2432"
                        border.width: 1
                        Text {
                            anchors.centerIn: parent
                            color: "#9aa2b2"
                            text: {
                                var d = new Date(timelineStartMs + index * 24 * 60 * 60 * 1000)
                                return (d.getMonth() + 1) + "/" + d.getDate()
                            }
                            font.pixelSize: 11
                        }
                    }
                }
            }

            Repeater {
                model: taskModel
                delegate: Item {
                    width: parent.width
                    height: rowHeight
                    y: 32 + index * rowHeight

                    Rectangle {
                        x: 0
                        y: 0
                        width: paddingLeft
                        height: rowHeight
                        color: index % 2 === 0 ? "#10131b" : "#0d1017"
                        border.color: "#1f2432"
                        border.width: 1
                        Text {
                            anchors.verticalCenter: parent.verticalCenter
                            anchors.left: parent.left
                            anchors.leftMargin: 12
                            text: model.title
                            color: "#f5f6fb"
                            elide: Text.ElideRight
                            width: parent.width - 24
                        }
                    }

                    Rectangle {
                        id: taskBar
                        height: rowHeight - 10
                        y: 5
                        color: "#2b6de0"
                        radius: 6
                        border.color: "#1e4ea8"
                        border.width: 1
                        property int startMs: model.startAt
                        property int endMs: model.dueAt

                        x: paddingLeft + clamp(dayIndexFor(startMs), 0, timelineDays - 1) * dayWidth
                        width: {
                            var startIndex = clamp(dayIndexFor(startMs), 0, timelineDays - 1)
                            var endIndex = clamp(dayIndexFor(endMs), 0, timelineDays - 1)
                            var span = Math.max(1, endIndex - startIndex + 1)
                            return span * dayWidth
                        }

                        MouseArea {
                            anchors.fill: parent
                            drag.target: taskBar
                            drag.axis: Drag.XAxis
                            onReleased: {
                                var dayMs = 24 * 60 * 60 * 1000
                                var newStartIndex = Math.round((taskBar.x - paddingLeft) / dayWidth)
                                newStartIndex = clamp(newStartIndex, 0, timelineDays - 1)
                                var newStart = timelineStartMs + newStartIndex * dayMs
                                var duration = taskBar.endMs - taskBar.startMs
                                var newEnd = newStart + Math.max(dayMs, duration)
                                taskModel.updateTaskDates(model.id, newStart, newEnd)
                            }
                            onClicked: {
                                if (!ganttLinkMode.checked) {
                                    return
                                }
                                if (root.pendingLinkId.length === 0) {
                                    root.pendingLinkId = model.id
                                    return
                                }
                                if (root.pendingLinkId !== model.id) {
                                    dependencyModel.addDependency(model.id, root.pendingLinkId)
                                }
                                root.pendingLinkId = ""
                            }
                        }

                        Rectangle {
                            width: 8
                            height: parent.height
                            radius: 4
                            color: "#3b7dff"
                            anchors.right: parent.right
                            MouseArea {
                                anchors.fill: parent
                                drag.target: parent
                                drag.axis: Drag.XAxis
                                onReleased: {
                                    var dayMs = 24 * 60 * 60 * 1000
                                    var endIndex = Math.round((taskBar.x + taskBar.width - paddingLeft) / dayWidth)
                                    endIndex = clamp(endIndex, 0, timelineDays - 1)
                                    var newEnd = timelineStartMs + endIndex * dayMs
                                    taskModel.updateTaskDates(model.id, taskBar.startMs, newEnd)
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    property string pendingLinkId: ""
}
