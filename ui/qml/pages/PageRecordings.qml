import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../components"

ScrollView {
    id: page
    clip: true
    function t(key) { return app.language, app.tr(key); }
    readonly property color fg: app.theme === "dark" ? "#f2f4ff" : "#141830"
    readonly property color muted: app.theme === "dark" ? "#aab3d6" : "#4a5170"

    ColumnLayout {
        width: page.availableWidth
        spacing: 14
        GlassCard {
            title: page.t("recordings")
            RowLayout {
                spacing: 10
                StatusBadge {
                    state: app.isRecording ? "live" : "unavailable"
                    label: app.isRecording ? page.t("recording") : page.t("unavailable")
                }
                Text { text: app.recordingStatus; color: page.muted; wrapMode: Text.Wrap; Layout.fillWidth: true }
            }
            Text {
                text: page.t("recording_path") + ": "
                      + (app.recordingPath.length > 0 ? app.recordingPath : "—")
                      + "  ·  " + page.t("recording_format") + ": " + app.recordingFormat
                color: page.fg; wrapMode: Text.Wrap; Layout.fillWidth: true
            }
            RowLayout {
                spacing: 10
                Button { text: page.t("start_recording"); enabled: !app.isRecording; onClicked: app.startRecording() }
                Button { text: page.t("stop_recording"); enabled: app.isRecording; onClicked: app.stopRecording() }
            }
            Text { text: page.t("recordings_empty"); color: page.muted }
            Text { text: app.engineReason; color: page.muted; wrapMode: Text.Wrap; Layout.fillWidth: true }
        }
    }
}
