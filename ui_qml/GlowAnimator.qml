import QtQuick 2.15

Item {
    id: root
    width: 220
    height: 52
    anchors.centerIn: parent
    visible: false

    property bool active: false
    property real expansion: 0
    property real opacityLevel: 0.0

    Rectangle {
        id: glowRing
        anchors.centerIn: parent
        width: parent.width + expansion
        height: parent.height + expansion
        radius: width / 2
        color: "transparent"
        border.width: 2
        border.color: "#3B82F6"
        opacity: opacityLevel

        gradient: Gradient {
            GradientStop { position: 0.0; color: "#3B82F6"; opacity: 0.35 }
            GradientStop { position: 0.55; color: "#3B82F6"; opacity: 0.18 }
            GradientStop { position: 1.0; color: "#3B82F6"; opacity: 0.0 }
        }
    }

    SequentialAnimation {
        id: pulseAnim
        running: root.active
        onStopped: {
            root.active = false
            root.expansion = 0
            root.opacityLevel = 0.0
            root.visible = false
        }

        onStarted: {
            root.visible = true
            root.expansion = 0
            root.opacityLevel = 0.6
        }

        NumberAnimation {
            target: root
            property: "expansion"
            from: 0
            to: 24
            duration: 800
            easing.type: Easing.OutCubic
        }

        NumberAnimation {
            target: root
            property: "opacityLevel"
            from: 0.6
            to: 0.0
            duration: 800
            easing.type: Easing.OutCubic
        }
    }

    Connections {
        target: root
        function onActiveChanged() {
            if (root.active) {
                pulseAnim.restart()
            }
        }
    }
}
