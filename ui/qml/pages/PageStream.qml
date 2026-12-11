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
            title: page.t("stream")
            RowLayout {
                spacing: 10
                StatusBadge {
                    state: app.isLive ? "live" : "unavailable"
                    label: app.isLive ? page.t("live") : page.t("not_live")
                }
                Text { text: app.streamStatus; color: page.muted; wrapMode: Text.Wrap; Layout.fillWidth: true }
            }
            Text { text: page.t("rtmp_url"); color: page.fg; font.bold: true }
            TextField {
                Layout.fillWidth: true
                text: app.rtmpUrl
                placeholderText: "rtmps://…"
                echoMode: TextInput.Normal
                onEditingFinished: app.rtmpUrl = text
            }
            Text { text: page.t("stream_key"); color: page.fg; font.bold: true }
            RowLayout {
                Layout.fillWidth: true
                spacing: 10
                TextField {
                    id: keyField
                    Layout.fillWidth: true
                    echoMode: TextInput.Password
                    placeholderText: app.hasStreamKey ? app.maskedStreamKey : page.t("stream_key_missing")
                    enabled: app.credentialStoreAvailable
                }
                Button {
                    text: page.t("save_key")
                    enabled: app.credentialStoreAvailable && keyField.text.length > 0
                    onClicked: { app.saveStreamKey(keyField.text); keyField.clear(); }
                }
                Button {
                    text: page.t("clear_key")
                    enabled: app.hasStreamKey
                    onClicked: app.clearStreamKey()
                }
            }
            Text {
                text: app.credentialStoreAvailable
                      ? (app.hasStreamKey ? page.t("stream_key_saved") : page.t("stream_key_missing"))
                        + " — " + page.t("key_never_shown")
                      : page.t("credential_store_unavailable")
                color: page.muted; wrapMode: Text.Wrap; Layout.fillWidth: true
            }
            RowLayout {
                spacing: 10
                Button { text: page.t("start_live"); enabled: !app.isLive; onClicked: app.startStream() }
                Button { text: page.t("end_live"); enabled: app.isLive; onClicked: app.stopStream() }
            }
        }

        GlassCard {
            title: page.t("preflight")
            Repeater {
                model: app.preflight
                delegate: RowLayout {
                    required property var modelData
                    Layout.fillWidth: true
                    spacing: 10
                    Text { text: modelData.group; color: page.muted; font.bold: true }
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 2
                        Text { text: modelData.name; color: page.fg; wrapMode: Text.Wrap; Layout.fillWidth: true }
                        Text { text: modelData.reason; color: page.muted; wrapMode: Text.Wrap; Layout.fillWidth: true }
                    }
                    StatusBadge { state: modelData.state; label: modelData.stateText }
                }
            }
        }
    }
}
