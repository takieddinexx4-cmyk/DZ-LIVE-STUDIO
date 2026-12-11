import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "components"
import "pages"

ApplicationWindow {
    id: window
    visible: true
    width: 1280
    height: 820
    minimumWidth: 900
    minimumHeight: 600
    title: "DZ LIVE STUDIO"

    LayoutMirroring.enabled: app.rtl
    LayoutMirroring.childrenInherit: true

    function t(key) { return app.language, app.tr(key); }
    readonly property color fg: app.theme === "dark" ? "#f2f4ff" : "#141830"
    readonly property color muted: app.theme === "dark" ? "#aab3d6" : "#4a5170"
    readonly property var pageIds: ["dashboard", "studio", "scenes", "sources", "audio",
                                    "stream", "chat", "alerts", "overlays", "recordings",
                                    "performance", "account", "settings", "diagnostics"]

    background: Rectangle {
        gradient: Gradient {
            GradientStop {
                position: 0
                color: app.theme === "dark" ? "#0b0f24" : "#dfe6ff"
            }
            GradientStop {
                position: 1
                color: app.theme === "dark" ? "#1b1035" : "#f6e8ff"
            }
        }
    }

    RowLayout {
        anchors.fill: parent
        anchors.margins: 14
        spacing: 14

        // Sidebar
        Rectangle {
            Layout.preferredWidth: 220
            Layout.fillHeight: true
            radius: 20
            color: app.theme === "dark"
                   ? Qt.rgba(0.08, 0.10, 0.22, app.performanceMode ? 0.98 : 0.72)
                   : Qt.rgba(1, 1, 1, app.performanceMode ? 0.98 : 0.62)
            border.width: 1
            border.color: app.theme === "dark" ? Qt.rgba(1, 1, 1, 0.16)
                                               : Qt.rgba(0.1, 0.12, 0.3, 0.14)

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 14
                spacing: 6

                Text {
                    text: "DZ LIVE STUDIO"
                    color: window.fg
                    font.pixelSize: 19
                    font.bold: true
                    Layout.fillWidth: true
                    wrapMode: Text.Wrap
                }
                Text {
                    text: window.t("app_subtitle")
                    color: window.muted
                    font.pixelSize: 12
                    Layout.fillWidth: true
                    wrapMode: Text.Wrap
                }
                Item { Layout.preferredHeight: 8 }

                Repeater {
                    model: window.pageIds
                    delegate: NavButton {
                        required property var modelData
                        text: window.t(modelData)
                        selected: app.currentPage === modelData
                        onClicked: app.currentPage = modelData
                    }
                }

                Item { Layout.fillHeight: true }

                StatusBadge {
                    state: app.isLive ? "live" : "unavailable"
                    label: app.isLive ? window.t("live") : window.t("not_live")
                }
                ComboBox {
                    Layout.fillWidth: true
                    model: ["ar", "en", "fr"]
                    currentIndex: Math.max(0, model.indexOf(app.language))
                    onActivated: app.language = currentText
                }
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 8
                    Button {
                        Layout.fillWidth: true
                        text: window.t(app.theme === "dark" ? "light" : "dark")
                        onClicked: app.theme = app.theme === "dark" ? "light" : "dark"
                    }
                    Switch {
                        text: window.t("performance_mode")
                        checked: app.performanceMode
                        onToggled: app.performanceMode = checked
                    }
                }
            }
        }

        // Content
        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 10

            Text {
                text: window.t(app.currentPage)
                color: window.fg
                font.pixelSize: 24
                font.bold: true
                Layout.fillWidth: true
            }

            StackLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                currentIndex: Math.max(0, window.pageIds.indexOf(app.currentPage))

                PageDashboard {}
                PageStudio {}
                PageScenes {}
                PageSources {}
                PageAudio {}
                PageStream {}
                PageChat {}
                PageAlerts {}
                PageOverlays {}
                PageRecordings {}
                PagePerformance {}
                PageAccount {}
                PageSettings {}
                PageDiagnostics {}
            }

            Text {
                visible: app.statusMessage.length > 0
                text: app.statusMessage
                color: window.muted
                wrapMode: Text.Wrap
                Layout.fillWidth: true
            }
        }
    }
}
