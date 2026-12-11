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
            title: page.t("performance")
            Text {
                visible: !app.perfValid
                text: page.t("unavailable")
                color: page.muted
            }
            Text {
                visible: app.perfValid
                text: page.t("cpu") + ": " + app.cpuPercent.toFixed(1) + "%"
                color: page.fg; font.pixelSize: 16
            }
            Text {
                visible: app.perfValid
                text: page.t("process_cpu") + ": " + app.processCpuPercent.toFixed(1) + "%"
                color: page.fg
            }
            Text {
                visible: app.perfValid
                text: page.t("memory") + ": " + app.memoryPercent.toFixed(0) + "% ("
                      + app.usedMemoryMb.toFixed(0) + " / " + app.totalMemoryMb.toFixed(0) + " MB)"
                color: page.fg; wrapMode: Text.Wrap; Layout.fillWidth: true
            }
            Text { text: page.t("cpu") + " — " + page.t("history"); color: page.muted }
            Row {
                Layout.fillWidth: true
                height: 90
                spacing: 2
                Repeater {
                    model: app.perfHistory
                    delegate: Item {
                        required property var modelData
                        width: 6
                        height: 90
                        Rectangle {
                            width: parent.width
                            height: Math.max(2, Math.min(90, modelData * 0.9))
                            anchors.bottom: parent.bottom
                            radius: 2
                            color: modelData > 85 ? "#ef4444" : modelData > 60 ? "#f59e0b" : "#22c55e"
                        }
                    }
                }
            }
            Switch {
                text: page.t("performance_mode")
                checked: app.performanceMode
                onToggled: app.performanceMode = checked
            }
        }
    }
}
