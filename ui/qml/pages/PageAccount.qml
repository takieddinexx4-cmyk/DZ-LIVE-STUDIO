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
            title: page.t("account")
            RowLayout {
                spacing: 10
                StatusBadge { state: "needs_setup"; label: page.t("account_not_linked") }
                StatusBadge { state: "needs_setup"; label: page.t("needs_setup") }
            }
            Text {
                text: app.qrState === "needs_setup" ? page.t("qr_needs_broker")
                                                    : page.t("qr_broker_explain")
                color: page.muted; wrapMode: Text.Wrap; Layout.fillWidth: true
            }
            Text {
                text: app.accountReason
                color: page.muted; wrapMode: Text.Wrap; Layout.fillWidth: true
            }
            Text {
                text: page.t("never_password")
                color: page.fg; wrapMode: Text.Wrap; Layout.fillWidth: true
            }
            Button {
                text: page.t("login_qr")
                onClicked: app.accountQrClicked()
            }
        }
    }
}
