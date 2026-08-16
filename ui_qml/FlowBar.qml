import QtQuick
import QtQuick.Controls
import QtQuick.Window

Window {
    id: root
    width: 220
    height: 52
    minimumWidth: 220
    minimumHeight: 52
    maximumWidth: 280
    maximumHeight: 52
    flags: Qt.FramelessWindowHint | Qt.WindowStaysOnTopHint | Qt.Tool
    color: "transparent"
    visible: true
    x: (Screen.width - width) / 2
    y: Screen.height - height - 32

    property bool recording: false
    property bool processing: false
    property bool success: false
    property bool error: false
    property list<float> waveformData: [0.18, 0.42, 0.62, 0.35, 0.7]
    property real glowOpacity: 0.0

    function setIdle() {
        recording = false
        processing = false
        success = false
        error = false
    }

    function setRecording() {
        recording = true
        processing = false
        success = false
        error = false
    }

    function setProcessing() {
        recording = false
        processing = true
        success = false
        error = false
    }

    function setSuccess() {
        recording = false
        processing = false
        success = true
        error = false
    }

    function setError() {
        recording = false
        processing = false
        success = false
        error = true
    }

    Behavior on width {
        NumberAnimation { duration: 200; easing.type: Easing.OutCubic }
    }

    Behavior on x {
        NumberAnimation { duration: 180; easing.type: Easing.OutCubic }
    }

    Behavior on y {
        NumberAnimation { duration: 180; easing.type: Easing.OutCubic }
    }

    Rectangle {
        id: pillBackground
        anchors.fill: parent
        radius: 26
        color: "rgba(28, 28, 30, 0.88)"
        border.width: 1
        border.color: "rgba(255, 255, 255, 0.08)"
        opacity: 1
        layer.enabled: true
        layer.effect: FastBlur {
            radius: 12
        }

        Rectangle {
            anchors.fill: parent
            radius: 26
            color: "rgba(28, 28, 30, 0.88)"
            border.width: 1
            border.color: "rgba(255, 255, 255, 0.08)"
        }

        Rectangle {
            id: glowRing
            width: 200
            height: 200
            radius: 100
            anchors.centerIn: parent
            color: "transparent"
            border.color: "#4da3ff"
            border.width: 2
            opacity: glowOpacity
            scale: 0.7

            SequentialAnimation {
                id: glowPulse
                running: recording
                loops: Animation.Infinite
                NumberAnimation { target: glowRing; property: "scale"; to: 1.2; duration: 800; easing.type: Easing.OutCubic }
                NumberAnimation { target: glowRing; property: "scale"; to: 0.7; duration: 800; easing.type: Easing.OutCubic }
            }
        }

        Rectangle {
            id: idleDot
            width: 8
            height: 8
            radius: 4
            color: "#9aa0a6"
            anchors.centerIn: parent
            visible: !recording && !processing && !success && !error
            opacity: 0.5

            SequentialAnimation {
                running: idleDot.visible
                loops: Animation.Infinite
                NumberAnimation { target: idleDot; property: "opacity"; to: 0.8; duration: 1000; easing.type: Easing.InOutSine }
                NumberAnimation { target: idleDot; property: "opacity"; to: 0.4; duration: 1000; easing.type: Easing.InOutSine }
            }
        }

        Row {
            id: waveformRow
            anchors.centerIn: parent
            spacing: 2
            visible: recording
            opacity: 1

            Repeater {
                model: 5
                delegate: Rectangle {
                    width: 3
                    height: Math.max(6, (waveformData[index] || 0.2) * 22)
                    radius: 2
                    color: index % 2 === 0 ? "#3cea70" : "#4da3ff"
                    anchors.verticalCenter: parent.verticalCenter

                    Behavior on height {
                        NumberAnimation { duration: 110; easing.type: Easing.OutCubic }
                    }
                }
            }
        }

        Rectangle {
            id: recDot
            anchors.left: parent.left
            anchors.leftMargin: 18
            anchors.verticalCenter: parent.verticalCenter
            width: 8
            height: 8
            radius: 4
            color: "#ff5a5f"
            visible: recording

            SequentialAnimation {
                running: recording
                loops: Animation.Infinite
                NumberAnimation { target: recDot; property: "opacity"; to: 1; duration: 450 }
                NumberAnimation { target: recDot; property: "opacity"; to: 0.35; duration: 450 }
            }
        }

        BusyIndicator {
            id: spinner
            anchors.centerIn: parent
            width: 16
            height: 16
            running: processing
            visible: processing
            palette.dark: "#4da3ff"
            palette.mid: "#4da3ff"
            palette.light: "#4da3ff"
        }

        Canvas {
            id: checkCanvas
            width: 18
            height: 18
            anchors.centerIn: parent
            visible: success
            opacity: success ? 1 : 0

            property real checkProgress: 0

            onPaint: {
                var ctx = getContext("2d");
                ctx.clearRect(0, 0, width, height);
                ctx.strokeStyle = "#31d07d";
                ctx.lineWidth = 2.5;
                ctx.lineCap = "round";
                ctx.lineJoin = "round";
                ctx.beginPath();
                ctx.moveTo(3, 9);
                ctx.lineTo(7, 13);
                ctx.lineTo(15, 4);
                ctx.stroke();
            }

            SequentialAnimation {
                running: success
                NumberAnimation { target: checkCanvas; property: "opacity"; to: 1; duration: 120 }
                PauseAnimation { duration: 600 }
                NumberAnimation { target: checkCanvas; property: "opacity"; to: 0; duration: 200 }
            }
        }

        Row {
            id: errorRow
            anchors.centerIn: parent
            spacing: 8
            visible: error
            opacity: error ? 1 : 0

            Rectangle {
                width: 12
                height: 12
                radius: 6
                color: "#ff5a5f"
                anchors.verticalCenter: parent.verticalCenter

                Text {
                    anchors.centerIn: parent
                    text: "!"
                    color: "white"
                    font.bold: true
                    font.pixelSize: 9
                }
            }

            Text {
                text: "Error"
                color: "#ff8a8a"
                font.pixelSize: 11
                font.bold: true
                anchors.verticalCenter: parent.verticalCenter
            }
        }

        Rectangle {
            id: cancelButton
            width: 18
            height: 18
            radius: 9
            color: "transparent"
            border.color: "rgba(255,255,255,0.2)"
            visible: recording
            anchors.right: parent.right
            anchors.rightMargin: 14
            anchors.verticalCenter: parent.verticalCenter

            Text {
                anchors.centerIn: parent
                text: "×"
                color: "#f3f5f7"
                font.pixelSize: 14
                font.bold: true
            }
        }
    }

    MouseArea {
        id: dragArea
        anchors.fill: parent
        drag.target: root
        drag.minimumX: 0
        drag.minimumY: 0
        drag.maximumX: Screen.width - root.width
        drag.maximumY: Screen.height - root.height

        onReleased: {
            const edgeThreshold = 24
            const rightDistance = Screen.width - (root.x + root.width)
            const leftDistance = root.x
            const bottomDistance = Screen.height - (root.y + root.height)

            if (bottomDistance < edgeThreshold) {
                root.y = Screen.height - root.height - 12
            }
            if (leftDistance < edgeThreshold) {
                root.x = 12
            }
            if (rightDistance < edgeThreshold) {
                root.x = Screen.width - root.width - 12
            }
        }
    }

    states: [
        State {
            name: "idle"
            when: !recording && !processing && !success && !error
            PropertyChanges { target: root; width: 220 }
            PropertyChanges { target: root; glowOpacity: 0 }
        },
        State {
            name: "recording"
            when: recording
            PropertyChanges { target: root; width: 280 }
            PropertyChanges { target: root; glowOpacity: 0.6 }
        },
        State {
            name: "processing"
            when: processing
            PropertyChanges { target: root; width: 220 }
            PropertyChanges { target: root; glowOpacity: 0.28 }
        },
        State {
            name: "success"
            when: success
            PropertyChanges { target: root; width: 220 }
            PropertyChanges { target: root; glowOpacity: 0 }
        },
        State {
            name: "error"
            when: error
            PropertyChanges { target: root; width: 220 }
            PropertyChanges { target: root; glowOpacity: 0.18 }
        }
    ]

    transitions: Transition {
        NumberAnimation { properties: "width,glowOpacity"; duration: 200; easing.type: Easing.OutCubic }
    }
}
