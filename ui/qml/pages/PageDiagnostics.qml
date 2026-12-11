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
            title: page.t("diagnostics")
            Text {
                text: page.t("engine") + ": " + app.engineState
                      + (app.engineVersion ? " (" + app.engineVersion + ")" : "")
                      + "\n" + app.engineReason
                color: page.muted; wrapMode: Text.Wrap; Layout.fillWidth: true
            }
            Button {
                text: page.t("copy")
                onClicked: app.copyDiagnostics()
            }
            Repeater {
                model: app.diagnostics
                delegate: Text {
                    required property var modelData
                    text: modelData
                    color: page.fg
                    font.family: "Consolas, monospace"
                    font.pixelSize: 12
                    wrapMode: Text.WrapAnywhere
                    Layout.fillWidth: true
                }
            }
        }
    }
}
