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
            title: page.t("settings")

            GridLayout {
                Layout.fillWidth: true
                columns: 2
                columnSpacing: 14
                rowSpacing: 10

                Text { text: page.t("language"); color: page.fg }
                ComboBox {
                    Layout.fillWidth: true
                    model: ["ar", "en", "fr"]
                    currentIndex: Math.max(0, model.indexOf(app.language))
                    onActivated: app.language = currentText
                }

                Text { text: page.t("theme"); color: page.fg }
                ComboBox {
                    Layout.fillWidth: true
                    model: ["dark", "light"]
                    currentIndex: Math.max(0, model.indexOf(app.theme))
                    onActivated: app.theme = currentText
                }

                Text { text: page.t("canvas_width"); color: page.fg }
                SpinBox {
                    Layout.fillWidth: true
                    from: 160; to: 7680; editable: true
                    value: app.canvasWidth
                    onValueModified: app.canvasWidth = value
                }

                Text { text: page.t("canvas_height"); color: page.fg }
                SpinBox {
                    Layout.fillWidth: true
                    from: 160; to: 7680; editable: true
                    value: app.canvasHeight
                    onValueModified: app.canvasHeight = value
                }

                Text { text: page.t("fps_label"); color: page.fg }
                SpinBox {
                    Layout.fillWidth: true
                    from: 1; to: 240; editable: true
                    value: app.fps
                    onValueModified: app.fps = value
                }

                Text { text: page.t("video_bitrate"); color: page.fg }
                SpinBox {
                    Layout.fillWidth: true
                    from: 100; to: 100000; editable: true
                    value: app.videoBitrateKbps
                    onValueModified: app.videoBitrateKbps = value
                }

                Text { text: page.t("audio_bitrate"); color: page.fg }
                SpinBox {
                    Layout.fillWidth: true
                    from: 16; to: 1024; editable: true
                    value: app.audioBitrateKbps
                    onValueModified: app.audioBitrateKbps = value
                }

                Text { text: page.t("encoder"); color: page.fg }
                ComboBox {
                    Layout.fillWidth: true
                    model: ["auto", "x264", "nvenc", "qsv", "amf"]
                    currentIndex: Math.max(0, model.indexOf(app.encoder))
                    onActivated: app.encoder = currentText
                }

                Text { text: page.t("recording_path"); color: page.fg }
                TextField {
                    Layout.fillWidth: true
                    text: app.recordingPath
                    onEditingFinished: app.recordingPath = text
                }

                Text { text: page.t("recording_format"); color: page.fg }
                ComboBox {
                    Layout.fillWidth: true
                    model: ["mp4", "mkv", "mov"]
                    currentIndex: Math.max(0, model.indexOf(app.recordingFormat))
                    onActivated: app.recordingFormat = currentText
                }

                Text { text: page.t("alert_cooldown"); color: page.fg }
                SpinBox {
                    Layout.fillWidth: true
                    from: 0; to: 60000; editable: true
                    value: app.alertCooldownMs
                    onValueModified: app.alertCooldownMs = value
                }

                Text { text: page.t("glass_opacity"); color: page.fg }
                Slider {
                    Layout.fillWidth: true
                    from: 0; to: 1
                    value: app.glassOpacity
                    onMoved: app.glassOpacity = value
                }

                Text { text: page.t("auth_broker_url"); color: page.fg }
                TextField {
                    Layout.fillWidth: true
                    text: app.authBrokerUrl
                    placeholderText: "https://…"
                    onEditingFinished: app.authBrokerUrl = text
                }
            }

            Switch {
                text: page.t("performance_mode")
                checked: app.performanceMode
                onToggled: app.performanceMode = checked
            }
            Switch {
                text: page.t("overlay_enabled")
                checked: app.overlayEnabled
                onToggled: app.overlayEnabled = checked
            }
            Switch {
                text: page.t("community_provider")
                checked: app.communityProviderEnabled
                onToggled: app.communityProviderEnabled = checked
            }
            Text {
                text: app.communityWarning
                color: "#f59e0b"
                wrapMode: Text.Wrap
                Layout.fillWidth: true
            }
            Text {
                visible: app.settingsErrors.length > 0
                text: page.t("settings_invalid") + ": " + app.settingsErrors.join(", ")
                color: "#ef4444"
                wrapMode: Text.Wrap
                Layout.fillWidth: true
            }
            Button {
                text: page.t("save")
                onClicked: app.saveSettings()
            }
        }
    }
}
