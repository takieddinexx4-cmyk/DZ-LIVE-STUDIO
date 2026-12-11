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
            title: page.t("audio")
            StatusBadge { state: "unavailable"; label: page.t("unavailable") }
            Text {
                text: page.t("audio_unavailable") + "\n" + app.engineReason
                color: page.muted; wrapMode: Text.Wrap; Layout.fillWidth: true
            }
            Text {
                text: page.t("audio_bitrate") + ": " + app.audioBitrateKbps + " kbps"
                color: page.fg
            }
        }
    }
}
