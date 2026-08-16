import QtQuick
import QtQuick.Controls
import QtQuick.Window

Window {
    id: root
    width: 260
    height: 64
    minimumWidth: 220
    minimumHeight: 52
    maximumWidth: 300
    maximumHeight: 72
    flags: Qt.FramelessWindowHint | Qt.WindowStaysOnTopHint | Qt.Tool
    color: "transparent"
    visible: true
    title: "FlowDictate"
    modality: Qt.NonModal
    opacity: 1.0

    property bool recording: false
    property bool processing: false
    property bool success: false
    property bool error: false
    property var waveformData: [0.18, 0.38, 0.62, 0.42, 0.74]
    property real glowOpacity: 0.0

    function syncFromApp() {
        if (!app)
            return;

        recording = app.recording;
        processing = app.processing;
        success = app.success;
        error = app.error;
        waveformData = app.waveformData;
        glowOpacity = app.glowOpacity;
    }

    function toggleWindowVisibility() {
        if (visible) {
            hide();
        } else {
            show();
            requestActivate();
        }
    }

    Component.onCompleted: {
        x = Math.max(0, (Screen.width - width) / 2)
        y = Math.max(0, Screen.height - height - 24)
        syncFromApp();
    }

    onVisibleChanged: {
        if (!visible)
            return;
        x = Math.max(0, (Screen.width - width) / 2)
        y = Math.max(0, Screen.height - height - 24)
    }

    Keys.onEscapePressed: {
        if (app && app.recording) {
            app.setUiState("idle");
        }
    }

    Connections {
        target: app

        function onRecordingChanged() {
            root.recording = app.recording;
        }

        function onProcessingChanged() {
            root.processing = app.processing;
        }

        function onSuccessChanged() {
            root.success = app.success;
        }

        function onErrorChanged() {
            root.error = app.error;
        }

        function onWaveformDataChanged() {
            root.waveformData = app.waveformData;
            root.glowOpacity = app.glowOpacity;
        }
    }

    FlowBar {
        id: flowBar
        anchors.fill: parent
        recording: root.recording
        processing: root.processing
        success: root.success
        error: root.error
        waveformData: root.waveformData
        glowOpacity: root.glowOpacity
    }
}
