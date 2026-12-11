import QtQuick

// state: available | unavailable | needs_setup | needs_action | unknown | live | test
Rectangle {
    id: root
    property string state: "unknown"
    property string label: ""

    readonly property color accent: state === "available" || state === "live" ? "#22c55e"
                                  : state === "needs_setup" || state === "needs_action"
                                    || state === "test" ? "#f59e0b"
                                  : state === "unavailable" ? "#ef4444" : "#94a3b8"

    radius: height / 2
    implicitHeight: 24
    implicitWidth: text.implicitWidth + 20
    color: Qt.rgba(accent.r, accent.g, accent.b, 0.18)
    border.width: 1
    border.color: Qt.rgba(accent.r, accent.g, accent.b, 0.65)

    Text {
        id: text
        anchors.centerIn: parent
        text: root.label
        color: root.accent
        font.pixelSize: 12
        font.bold: true
    }
}
