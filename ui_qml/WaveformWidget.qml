import QtQuick 2.15

Item {
    id: root
    width: 120
    height: 32
    implicitWidth: 120
    implicitHeight: 32

    property bool recording: false
    property list<float> waveformData: [0.1, 0.2, 0.3, 0.15, 0.5]

    Rectangle {
        id: glowBackground
        anchors.fill: parent
        radius: 16
        color: "transparent"
        opacity: recording ? 0.22 : 0.08

        Behavior on opacity {
            NumberAnimation { duration: 180; easing.type: Easing.OutCubic }
        }
    }

    Row {
        id: barRow
        anchors.centerIn: parent
        spacing: 2

        Repeater {
            model: 5
            delegate: Rectangle {
                id: bar
                width: 3
                height: root.recording ? Math.max(4, waveformData[index] * 28) : 4
                radius: 2
                anchors.verticalCenter: parent.verticalCenter
                color: "#34D399"
                opacity: root.recording ? 1.0 : 0.7

                gradient: Gradient {
                    GradientStop { position: 0.0; color: "#34D399" }
                    GradientStop { position: 1.0; color: "#3B82F6" }
                }

                Behavior on height {
                    NumberAnimation {
                        duration: 80
                        easing.type: Easing.OutCubic
                    }
                }

                Behavior on opacity {
                    NumberAnimation {
                        duration: 180
                        easing.type: Easing.OutCubic
                    }
                }
            }
        }
    }

    SequentialAnimation {
        id: idlePulse
        running: !recording
        loops: Animation.Infinite

        NumberAnimation {
            target: barRow
            property: "scaleY"
            to: 1.08
            duration: 1100
            easing.type: Easing.InOutSine
        }
        NumberAnimation {
            target: barRow
            property: "scaleY"
            to: 0.96
            duration: 1100
            easing.type: Easing.InOutSine
        }
    }
}
