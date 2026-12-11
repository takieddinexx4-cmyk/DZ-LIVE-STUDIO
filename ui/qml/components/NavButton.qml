import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Button {
    id: root
    property bool selected: false
    Layout.fillWidth: true
    implicitHeight: 40

    background: Rectangle {
        radius: 12
        color: root.selected
               ? Qt.rgba(0.35, 0.45, 1.0, app.performanceMode ? 0.95 : 0.55)
               : (root.hovered ? Qt.rgba(1, 1, 1, app.theme === "dark" ? 0.10 : 0.35)
                               : "transparent")
        border.width: root.selected ? 1 : 0
        border.color: Qt.rgba(1, 1, 1, 0.35)
        Behavior on color {
            enabled: !app.performanceMode
            ColorAnimation { duration: 140 }
        }
    }
    contentItem: Text {
        text: root.text
        color: app.theme === "dark" ? "#f2f4ff" : "#141830"
        font.pixelSize: 14
        font.bold: root.selected
        horizontalAlignment: Text.AlignLeft
        verticalAlignment: Text.AlignVCenter
        leftPadding: 12
        elide: Text.ElideRight
    }
}
