import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Dialog {
    id: root

    anchors.centerIn: Overlay.overlay
    width: Math.min(540, parent.width - 40)
    modal: true
    title: uiText.text("connection/title")
    padding: 24

    function configure() {
        profileName.text = recovery.state.profileName
        configuration.text = recovery.state.configuration
        identity.text = recovery.state.identity
        open()
    }

    background: Rectangle {
        color: UiTheme.panelBackground
        radius: UiTheme.panelRadius
        border.color: UiTheme.panelBorder
    }
    contentItem: ColumnLayout {
        spacing: 12

        AppLabel { Layout.fillWidth: true; text: uiText.text("connection/description") }
        AppLabel { text: uiText.text("connection/name") }
        AppTextField { id: profileName; Layout.fillWidth: true; Accessible.name: uiText.text("connection/name") }
        AppLabel { text: uiText.text("connection/configuration") }
        AppTextField { id: configuration; Layout.fillWidth: true; Accessible.name: uiText.text("connection/configuration") }
        AppLabel { text: uiText.text("connection/identity") }
        AppTextField { id: identity; Layout.fillWidth: true; Accessible.name: uiText.text("connection/identity") }
        AppLabel { Layout.fillWidth: true; text: uiText.text("connection/keyring"); color: UiTheme.textMuted }
        RowLayout {
            Layout.alignment: Qt.AlignRight
            AppButton { text: uiText.text("actions/close"); onClicked: root.close() }
            AppButton {
                text: uiText.text("actions/connect")
                tone: "primary"
                enabled: profileName.text.trim().length && configuration.text.startsWith("/") && identity.text.length
                onClicked: {
                    recovery.connectProfile(profileName.text.trim(), configuration.text, identity.text)
                    root.close()
                }
            }
        }
    }
}
