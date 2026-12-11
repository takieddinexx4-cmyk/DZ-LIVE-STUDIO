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
            title: page.t("studio")
            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 340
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
            Text {
                text: app.canvasWidth + "×" + app.canvasHeight + " @ " + app.fps + " fps"
                color: page.fg
            }
            RowLayout {
                spacing: 10
                StatusBadge {
                    state: app.isLive ? "live" : "unavailable"
                    label: app.isLive ? page.t("live") : page.t("not_live")
                }
                Button { text: page.t("start_live"); enabled: !app.isLive; onClicked: app.startStream() }
                Button { text: page.t("end_live"); enabled: app.isLive; onClicked: app.stopStream() }
            }
        }

        GlassCard {
            title: page.t("scenes")
            Repeater {
                model: app.scenes
                delegate: RowLayout {
                    required property var modelData
                    Layout.fillWidth: true
                    spacing: 10
                    Text {
                        text: modelData.name + " (" + modelData.sourceCount + ")"
                        color: page.fg; Layout.fillWidth: true; elide: Text.ElideRight
                    }
                    StatusBadge {
                        visible: modelData.active
                        state: "available"
                        label: page.t("active")
                    }
                    Button {
                        text: page.t("select")
                        enabled: !modelData.active
                        onClicked: app.setActiveScene(modelData.id)
                    }
                }
            }
            Text {
                visible: app.scenes.length === 0
                text: page.t("no_scenes"); color: page.muted
            }
        }
    }
}
