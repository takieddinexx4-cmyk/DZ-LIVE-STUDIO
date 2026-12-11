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
            title: page.t("sources")
            Text {
                text: page.t("sources_note")
                color: page.muted; wrapMode: Text.Wrap; Layout.fillWidth: true
            }
            RowLayout {
                Layout.fillWidth: true
                spacing: 10
                ComboBox {
                    id: kindBox
                    Layout.fillWidth: true
                    model: ["display_capture", "window_capture", "game_capture", "webcam",
                            "image", "media", "text", "color", "audio_input",
                            "audio_output", "browser_source"]
                }
                Button {
                    text: page.t("add_source")
                    onClicked: app.addSource(kindBox.currentText)
                }
            }
            Repeater {
                model: app.activeSources
                delegate: RowLayout {
                    required property var modelData
                    Layout.fillWidth: true
                    spacing: 10
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 2
                        Text { text: modelData.name; color: page.fg; elide: Text.ElideRight; Layout.fillWidth: true }
                        Text { text: modelData.kind; color: page.muted }
                    }
                    Switch {
                        text: page.t("visible")
                        checked: modelData.visible
                        onToggled: app.toggleSourceVisible(modelData.id)
                    }
                    Button {
                        text: page.t("remove")
                        onClicked: app.removeSource(modelData.id)
                    }
                }
            }
            Text {
                visible: app.activeSources.length === 0
                text: page.t("no_sources"); color: page.muted
            }
        }
    }
}
