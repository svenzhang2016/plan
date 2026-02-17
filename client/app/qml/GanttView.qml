import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root
    property int dayWidth: 40
    property int rowHeight: 36
    property int paddingLeft: 140
    property int timelineDays: 14
    property int dayWidthMin: 20
    property int dayWidthMax: 120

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

            Rectangle {
                id: dragTooltip
                visible: false
                color: "#0f1118"
                border.color: "#2b3040"
                border.width: 1
                radius: 6
                width: 180
                height: 28
                Text {
                    id: dragTooltipText
                    anchors.centerIn: parent
                    color: "#f5f6fb"
                    font.pixelSize: 12
                    text: ""
                }
            }

            Rectangle {
                Layout.fillWidth: true
                height: 28
                color: "#151823"
                border.color: "#1f2432"
                border.width: 1
                RowLayout {
                    anchors.fill: parent
                    anchors.margins: 6
                    spacing: 8
                    Label {
                        text: "Dependencies"
                        color: "#9aa2b2"
                    }
                    Item { Layout.fillWidth: true }
                    ComboBox {
                        id: depFrom
                        model: taskModel
                        textRole: "title"
                        valueRole: "id"
                        Layout.preferredWidth: 200
                    }
                    Label { text: "->"; color: "#9aa2b2" }
                    ComboBox {
                        id: depTo
                        model: taskModel
                        textRole: "title"
                        valueRole: "id"
                        Layout.preferredWidth: 200
                    }
                    Button {
                        text: "Add"
                        onClicked: {
                            if (depFrom.currentValue && depTo.currentValue && depFrom.currentValue !== depTo.currentValue) {
                                dependencyModel.addDependency(depTo.currentValue, depFrom.currentValue)
                            }
                        }
                    }
                    Button {
                        text: "Remove"
                        onClicked: {
                            if (!depFrom.currentValue || !depTo.currentValue) {
                                return
                            }
                            for (var i = 0; i < dependencyModel.rowCount; i++) {
                                var dep = dependencyModel.get(i)
                                if (dep.taskId === depTo.currentValue && dep.dependsOnTaskId === depFrom.currentValue) {
                                    dependencyModel.removeDependency(dep.id)
                                    break
                                }
                            }
                        }
                    }
                }
            }
            Button {
                text: "-"
                onClicked: dayWidth = clamp(dayWidth - 10, dayWidthMin, dayWidthMax)
            }
            Button {
                text: "+"
                onClicked: dayWidth = clamp(dayWidth + 10, dayWidthMin, dayWidthMax)
            }
            Label {
                text: "Timeline"
                color: "#f5f6fb"
                font.pixelSize: 16
            }
            ComboBox {
                id: zoomPreset
                model: ["14d", "30d", "90d"]
                onActivated: {
                    if (currentText === "14d") {
                        timelineDays = 14
                    } else if (currentText === "30d") {
                        timelineDays = 30
                    } else {
                        timelineDays = 90
                    }
                    dependencyCanvas.requestPaint()
                }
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
            Label {
                id: dependencyStatus
                text: ""
                color: "#ff9c9c"
                font.pixelSize: 12
            }
        }

        Flickable {
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            contentWidth: paddingLeft + timelineDays * dayWidth + 40
            contentHeight: taskModel.rowCount * rowHeight + 60

            MouseArea {
                anchors.fill: parent
                acceptedButtons: Qt.NoButton
                onWheel: {
                    if (wheel.angleDelta.y > 0) {
                        dayWidth = clamp(dayWidth + 10, dayWidthMin, dayWidthMax)
                    } else if (wheel.angleDelta.y < 0) {
                        dayWidth = clamp(dayWidth - 10, dayWidthMin, dayWidthMax)
                    }
                }
            }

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
                        property int progress: model.progress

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
                                dragTooltip.visible = false
                            }
                            onPositionChanged: {
                                var dayMs = 24 * 60 * 60 * 1000
                                var newStartIndex = Math.round((taskBar.x - paddingLeft) / dayWidth)
                                newStartIndex = clamp(newStartIndex, 0, timelineDays - 1)
                                var newStart = timelineStartMs + newStartIndex * dayMs
                                var duration = taskBar.endMs - taskBar.startMs
                                var newEnd = newStart + Math.max(dayMs, duration)
                                dragTooltip.x = taskBar.x + 20
                                dragTooltip.y = taskBar.y - 24
                                dragTooltip.visible = true
                                dragTooltipText.text = new Date(newStart).toLocaleDateString() + " -> " + new Date(newEnd).toLocaleDateString()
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
                            id: progressFill
                            height: parent.height
                            width: Math.max(6, parent.width * (taskBar.progress / 100))
                            color: "#53b0ff"
                            radius: 6
                        }

                        Rectangle {
                            id: progressHandle
                            width: 10
                            height: parent.height
                            radius: 4
                            color: "#7cc4ff"
                            x: progressFill.width - width / 2
                            MouseArea {
                                anchors.fill: parent
                                drag.target: parent
                                drag.axis: Drag.XAxis
                                onPositionChanged: {
                                    var ratio = (progressHandle.x + progressHandle.width / 2) / taskBar.width
                                    var percent = Math.round(clamp(ratio, 0, 1) * 100)
                                    taskModel.updateTaskProgress(model.id, percent)
                                    dragTooltip.x = taskBar.x + taskBar.width / 2
                                    dragTooltip.y = taskBar.y - 24
                                    dragTooltip.visible = true
                                    dragTooltipText.text = "Progress: " + percent + "%"
                                }
                                onReleased: { dragTooltip.visible = false }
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
                                    dragTooltip.visible = false
                                }
                                onPositionChanged: {
                                    var dayMs = 24 * 60 * 60 * 1000
                                    var endIndex = Math.round((taskBar.x + taskBar.width - paddingLeft) / dayWidth)
                                    endIndex = clamp(endIndex, 0, timelineDays - 1)
                                    var newEnd = timelineStartMs + endIndex * dayMs
                                    dragTooltip.x = taskBar.x + taskBar.width + 10
                                    dragTooltip.y = taskBar.y - 24
                                    dragTooltip.visible = true
                                    dragTooltipText.text = "End: " + new Date(newEnd).toLocaleDateString()
                                }
                            }
                        }
                    }

                }
            }

            Canvas {
                id: dependencyCanvas
                anchors.fill: parent
                onPaint: {
                    var ctx = getContext("2d")
                    ctx.clearRect(0, 0, width, height)
                    ctx.strokeStyle = "#6a748a"
                    ctx.lineWidth = 1

                    for (var i = 0; i < dependencyModel.rowCount; i++) {
                        var dep = dependencyModel.get(i)
                        var toIndex = taskModel.indexOfId(dep.taskId)
                        var fromIndex = taskModel.indexOfId(dep.dependsOnTaskId)
                        if (toIndex < 0 || fromIndex < 0) {
                            continue
                        }

                        var fromY = 32 + fromIndex * rowHeight + rowHeight / 2
                        var toY = 32 + toIndex * rowHeight + rowHeight / 2
                        var toTask = taskModel.taskById(dep.taskId)
                        var toStart = toTask.startAt
                        var toX = paddingLeft
                        if (toStart) {
                            toX = paddingLeft + clamp(dayIndexFor(toStart), 0, timelineDays - 1) * dayWidth
                        }
                        toX = Math.max(toX, paddingLeft + 40)

                        var midX = paddingLeft + 24 + ((toX - paddingLeft - 24) / 2)
                        ctx.beginPath()
                        ctx.moveTo(paddingLeft, fromY)
                        ctx.lineTo(paddingLeft + 24, fromY)
                        ctx.lineTo(midX, fromY)
                        ctx.lineTo(midX, toY)
                        ctx.lineTo(toX, toY)
                        ctx.stroke()

                        ctx.beginPath()
                        ctx.moveTo(toX, toY)
                        ctx.lineTo(toX - 6, toY - 4)
                        ctx.lineTo(toX - 6, toY + 4)
                        ctx.closePath()
                        ctx.fillStyle = "#6a748a"
                        ctx.fill()
                    }
                }
            }
        }
    }

    Connections {
        target: dependencyModel
        function onDependencyCreated() { dependencyCanvas.requestPaint() }
        function onDependencyDeleted() { dependencyCanvas.requestPaint() }
        function onDependencyError(message) {
            dependencyStatus.text = message
            dependencyStatusTimer.restart()
        }
    }

    Timer {
        id: dependencyStatusTimer
        interval: 2500
        repeat: false
        onTriggered: dependencyStatus.text = ""
    }

    Connections {
        target: taskModel
        function onTaskUpdated() { dependencyCanvas.requestPaint() }
        function onTaskCreated() { dependencyCanvas.requestPaint() }
        function onTaskDeleted() { dependencyCanvas.requestPaint() }
    }

    property string pendingLinkId: ""
}
