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
            title: page.t("alerts")
            RowLayout {
                spacing: 10
                Button {
                    text: page.t("generate_test") + " — gift"
                    onClicked: app.generateTestEvent("gift")
                }
                Button {
                    text: page.t("generate_test") + " — follow"
                    onClicked: app.generateTestEvent("follow")
                }
                Button { text: page.t("dismiss"); enabled: app.alerts.length > 0; onClicked: app.dismissAlert() }
                Button { text: page.t("clear"); enabled: app.alerts.length > 0; onClicked: app.clearAlerts() }
            }
            Text {
                visible: app.alerts.length === 0
                text: page.t("alerts_empty"); color: page.muted
            }
            Repeater {
                model: app.alerts
                delegate: RowLayout {
                    required property var modelData
                    Layout.fillWidth: true
                    spacing: 8
                    StatusBadge { visible: modelData.isTest; state: "test"; label: "TEST" }
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 2
                        Text { text: modelData.title; color: page.fg; font.bold: true; wrapMode: Text.Wrap; Layout.fillWidth: true }
                        Text { text: modelData.body; color: page.muted; wrapMode: Text.Wrap; Layout.fillWidth: true }
                    }
                }
            }
        }
    }
}
