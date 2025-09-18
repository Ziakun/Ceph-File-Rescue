import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: root

    signal configureRequested()

    color: UiTheme.panelBackground
    radius: UiTheme.panelRadius
    border.color: UiTheme.panelBorder

    ScrollView {
        anchors.fill: parent
        anchors.margins: 18
        contentWidth: availableWidth
        clip: true

        ColumnLayout {
            width: parent.width
            spacing: 14

            AppLabel {
                text: uiText.text("source/title")
                color: UiTheme.textPrimary
                font.pixelSize: 15 + UiTypography.navigationFontDelta
                font.weight: Font.DemiBold
            }
            AppLabel { Layout.fillWidth: true; text: uiText.text("source/profile") }
            AppComboBox {
                Layout.fillWidth: true
                model: recovery.state.profiles || []
                textRole: "name"
                displayText: recovery.state.profileName
                enabled: !recovery.state.busy && !recovery.state.opened
                onActivated: function(index) { recovery.loadProfile(index) }
            }
            AppLabel { Layout.fillWidth: true; text: uiText.text("source/connectHelp"); color: UiTheme.textMuted }
            RowLayout {
                AppButton {
                    text: uiText.text("actions/connect")
                    compact: true
                    enabled: !recovery.state.busy && !recovery.state.opened
                    onClicked: recovery.connectProfile(recovery.state.profileName, recovery.state.configuration, recovery.state.identity)
                }
                AppButton {
                    text: uiText.text("actions/configure")
                    compact: true
                    enabled: !recovery.state.busy && !recovery.state.opened
                    onClicked: root.configureRequested()
                }
            }
            Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: UiTheme.panelBorder }
            SourcePicker {
                Layout.fillWidth: true
                title: uiText.text("source/pool")
                items: recovery.state.pools || []
                selectedIndex: recovery.state.poolIndex
                searchable: true
                enabled: recovery.state.connected && !recovery.state.busy && !recovery.state.opened
                onSelected: function(index) { recovery.selectPool(index) }
            }
            SourcePicker {
                Layout.fillWidth: true
                title: uiText.text("source/image")
                items: recovery.state.images || []
                selectedIndex: recovery.state.imageIndex
                searchable: true
                enabled: recovery.state.connected && !recovery.state.busy && !recovery.state.opened
                onSelected: function(index) { recovery.selectImage(index) }
            }
            SourcePicker {
                Layout.fillWidth: true
                title: uiText.text("source/snapshot")
                items: recovery.state.snapshots || []
                selectedIndex: recovery.state.snapshotIndex
                extraKey: "timestamp"
                enabled: recovery.state.connected && !recovery.state.busy && !recovery.state.opened
                onSelected: function(index) { recovery.selectSnapshot(index) }
            }
            AppLabel { Layout.fillWidth: true; text: uiText.text("source/openHelp"); color: UiTheme.textMuted }
            AppButton {
                Layout.fillWidth: true
                text: recovery.state.opened ? uiText.text("actions/close") : uiText.text("actions/open")
                tone: "primary"
                enabled: !recovery.state.busy && (recovery.state.opened || (recovery.state.connected && recovery.state.snapshotIndex >= 0))
                onClicked: recovery.state.opened ? recovery.closeSession() : recovery.openSnapshot()
            }
            SourcePicker {
                Layout.fillWidth: true
                visible: recovery.state.opened
                title: uiText.text("source/filesystem")
                items: (recovery.state.filesystems || []).map(function(entry) {
                    return { "name": entry.name + "  ·  " + entry.type + (entry.label ? "  ·  " + entry.label : "") }
                })
                selectedIndex: recovery.state.filesystemIndex
                enabled: !recovery.state.busy
                onSelected: function(index) { recovery.mountFilesystem(index) }
            }
            AppLabel {
                Layout.fillWidth: true
                visible: recovery.state.opened
                text: uiText.text("source/filesystemHelp")
                color: UiTheme.textMuted
            }
        }
    }
}
