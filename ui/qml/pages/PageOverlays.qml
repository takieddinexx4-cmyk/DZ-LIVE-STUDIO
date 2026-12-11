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
            title: page.t("overlay_server")
            RowLayout {
                spacing: 10
                StatusBadge {
                    state: app.overlayRunning ? "available" : "unavailable"
                    label: app.overlayRunning ? page.t("ready") : page.t("server_stopped")
                }
                Button {
                    text: page.t("start_server")
                    enabled: !app.overlayRunning
                    onClicked: app.startOverlay()
                }
                Button {
                    text: page.t("stop_server")
                    enabled: app.overlayRunning
                    onClicked: app.stopOverlay()
                }
            }
            Text {
                text: page.t("server_localhost_only")
                color: page.muted; wrapMode: Text.Wrap; Layout.fillWidth: true
            }
            Text {
                visible: app.overlayRunning
                text: app.overlayEventsUrl
                color: page.muted; wrapMode: Text.WrapAnywhere; Layout.fillWidth: true
            }
        }

        GlassCard {
            title: page.t("overlays")
            Repeater {
                model: app.widgets
                delegate: ColumnLayout {
                    required property var modelData
                    Layout.fillWidth: true
                    spacing: 4
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 10
                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 2
                            Text { text: modelData.name; color: page.fg; font.bold: true; wrapMode: Text.Wrap; Layout.fillWidth: true }
                            Text {
                                text: modelData.id
                                      + (modelData.requiredEvents ? " · " + modelData.requiredEvents : "")
                                color: page.muted; wrapMode: Text.Wrap; Layout.fillWidth: true
                            }
                        }
                        Button {
                            text: page.t("copy_url")
                            enabled: app.overlayRunning && modelData.url.length > 0
                            onClicked: app.copyText(modelData.url)
                        }
                    }
                    Text {
                        visible: app.overlayRunning
                        text: modelData.url
                        color: page.muted; wrapMode: Text.WrapAnywhere; Layout.fillWidth: true
                        font.pixelSize: 12
                    }
                }
            }
        }
    }
}
