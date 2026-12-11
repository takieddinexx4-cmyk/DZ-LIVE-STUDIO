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
            title: page.t("scenes")
            RowLayout {
                Layout.fillWidth: true
                spacing: 10
                TextField {
                    id: newSceneName
                    Layout.fillWidth: true
                    placeholderText: page.t("scene_name")
                }
                Button {
                    text: page.t("add_scene")
                    onClicked: { app.addScene(newSceneName.text); newSceneName.clear(); }
                }
            }
            Repeater {
                model: app.scenes
                delegate: RowLayout {
                    required property var modelData
                    Layout.fillWidth: true
                    spacing: 10
                    TextField {
                        Layout.fillWidth: true
                        text: modelData.name
                        onEditingFinished: app.renameScene(modelData.id, text)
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
                    Button {
                        text: page.t("remove")
                        onClicked: app.removeScene(modelData.id)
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
