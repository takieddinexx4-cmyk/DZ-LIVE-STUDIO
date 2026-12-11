import QtQuick
import QtQuick.Layouts

// Glassmorphism card. Transparency/animation reduce in performance mode.
Rectangle {
    id: root
    property string title: ""
    property color fg: app.theme === "dark" ? "#f2f4ff" : "#141830"
    property color muted: app.theme === "dark" ? "#aab3d6" : "#4a5170"
    default property alias content: body.data

    radius: 18
    color: app.theme === "dark"
           ? Qt.rgba(0.10, 0.12, 0.24, app.performanceMode ? 0.97 : app.glassOpacity)
           : Qt.rgba(1, 1, 1, app.performanceMode ? 0.97 : Math.max(app.glassOpacity, 0.55))
    border.width: 1
    border.color: app.theme === "dark" ? Qt.rgba(1, 1, 1, 0.18) : Qt.rgba(0.1, 0.12, 0.3, 0.16)

    Behavior on color {
        enabled: !app.performanceMode
        ColorAnimation { duration: 180 }
    }

    implicitHeight: layout.implicitHeight + 28
    Layout.fillWidth: true

    ColumnLayout {
        id: layout
        anchors.fill: parent
        anchors.margins: 14
        spacing: 10

        Text {
            visible: root.title.length > 0
            text: root.title
            color: root.fg
            font.pixelSize: 17
            font.bold: true
            Layout.fillWidth: true
            wrapMode: Text.Wrap
        }
        ColumnLayout {
            id: body
            Layout.fillWidth: true
            spacing: 8
        }
    }
}
