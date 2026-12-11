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
            title: page.t("chat")
            RowLayout {
                spacing: 10
                ComboBox {
                    id: testKind
                    model: ["chat", "follow", "gift", "like", "join", "subscribe", "share"]
                }
                Button {
                    text: page.t("generate_test")
                    onClicked: app.generateTestEvent(testKind.currentText)
                }
                Button { text: page.t("clear"); onClicked: app.clearChat() }
            }
            Text {
                visible: app.chatMessages.length === 0
                text: page.t("chat_empty") + " (" + page.t("no_events_yet") + ")"
                color: page.muted; wrapMode: Text.Wrap; Layout.fillWidth: true
            }
            Repeater {
                model: app.chatMessages
                delegate: RowLayout {
                    required property var modelData
                    Layout.fillWidth: true
                    spacing: 8
                    StatusBadge {
                        visible: modelData.isTest
                        state: "test"
                        label: "TEST"
                    }
                    Text {
                        Layout.fillWidth: true
                        wrapMode: Text.Wrap
                        color: page.fg
                        text: (modelData.displayName || modelData.user) + ": " + modelData.message
                    }
                    Text { text: modelData.time; color: page.muted }
                }
            }
        }

        GlassCard {
            title: page.t("top_gifters")
            Repeater {
                model: app.topGifters
                delegate: RowLayout {
                    required property var modelData
                    required property int index
                    Layout.fillWidth: true
                    spacing: 8
                    Text { text: (index + 1) + "."; color: page.muted }
                    Text {
                        text: modelData.displayName || modelData.username
                        color: page.fg; Layout.fillWidth: true; elide: Text.ElideRight
                    }
                    StatusBadge { visible: modelData.isTest; state: "test"; label: "TEST" }
                    Text { text: modelData.score; color: page.fg; font.bold: true }
                }
            }
            Text {
                visible: app.topGifters.length === 0
                text: page.t("no_events_yet"); color: page.muted
            }
        }

        GlassCard {
            title: page.t("top_likers")
            Repeater {
                model: app.topLikers
                delegate: RowLayout {
                    required property var modelData
                    required property int index
                    Layout.fillWidth: true
                    spacing: 8
                    Text { text: (index + 1) + "."; color: page.muted }
                    Text {
                        text: modelData.displayName || modelData.username
                        color: page.fg; Layout.fillWidth: true; elide: Text.ElideRight
                    }
                    StatusBadge { visible: modelData.isTest; state: "test"; label: "TEST" }
                    Text { text: modelData.score; color: page.fg; font.bold: true }
                }
            }
            Text {
                visible: app.topLikers.length === 0
                text: page.t("no_events_yet"); color: page.muted
            }
        }
    }
}
