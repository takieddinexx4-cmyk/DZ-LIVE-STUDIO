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
            title: page.t("dashboard")
            RowLayout {
                Layout.fillWidth: true
                spacing: 10
                StatusBadge {
                    state: app.isLive ? "live" : "unavailable"
                    label: app.isLive ? page.t("live") : page.t("not_live")
                }
                Text {
                    text: app.streamStatus
                    color: page.muted
                    Layout.fillWidth: true
                    wrapMode: Text.Wrap
                }
            }
            RowLayout {
                spacing: 10
                Button { text: page.t("start_live"); enabled: !app.isLive; onClicked: app.startStream() }
                Button { text: page.t("end_live"); enabled: app.isLive; onClicked: app.stopStream() }
                Button { text: page.t("start_recording"); enabled: !app.isRecording; onClicked: app.startRecording() }
                Button { text: page.t("stop_recording"); enabled: app.isRecording; onClicked: app.stopRecording() }
            }
            Text {
                text: page.t("account_not_linked") + " — " + app.accountReason
                color: page.muted; wrapMode: Text.Wrap; Layout.fillWidth: true
            }
            Text {
                text: page.t("viewers") + ": " + app.viewerCount
                color: page.fg
            }
            Text {
                text: app.perfValid
                      ? page.t("cpu") + ": " + app.cpuPercent.toFixed(0) + "%   "
                        + page.t("memory") + ": " + app.memoryPercent.toFixed(0) + "% ("
                        + app.usedMemoryMb.toFixed(0) + " / " + app.totalMemoryMb.toFixed(0) + " MB)"
                      : page.t("cpu") + " / " + page.t("memory") + ": " + page.t("unavailable")
                color: page.fg; wrapMode: Text.Wrap; Layout.fillWidth: true
            }
        }

        GlassCard {
            title: page.t("how_can_i_stream")
            Repeater {
                model: app.outputPaths
                delegate: RowLayout {
                    required property var modelData
                    Layout.fillWidth: true
                    spacing: 10
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 2
                        Text { text: modelData.name; color: page.fg; font.bold: true; wrapMode: Text.Wrap; Layout.fillWidth: true }
                        Text { text: modelData.reason; color: page.muted; wrapMode: Text.Wrap; Layout.fillWidth: true }
                    }
                    StatusBadge { state: modelData.state; label: modelData.stateText }
                    StatusBadge {
                        visible: modelData.recommended
                        state: "available"
                        label: page.t("recommended")
                    }
                    Button {
                        text: modelData.selected ? page.t("selected") : page.t("select")
                        enabled: modelData.state === "available" && !modelData.selected
                        onClicked: app.selectOutputPath(modelData.id)
                    }
                }
            }
        }

        GlassCard {
            title: page.t("studio")
            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 220
                radius: 14
                color: app.theme === "dark" ? Qt.rgba(0, 0, 0, 0.35) : Qt.rgba(0.1, 0.12, 0.3, 0.10)
                border.width: 1
                border.color: Qt.rgba(1, 1, 1, 0.18)
                Text {
                    anchors.centerIn: parent
                    width: parent.width - 32
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.Wrap
                    color: page.muted
                    text: page.t("preview_unavailable") + "\n" + app.engineReason
                }
            }
        }

        GlassCard {
            title: page.t("diagnostics")
            Repeater {
                model: app.capabilities
                delegate: RowLayout {
                    required property var modelData
                    Layout.fillWidth: true
                    spacing: 10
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
