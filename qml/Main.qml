import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Dialogs
import QtCore

ApplicationWindow {
    id: root

    width: 1380
    height: 920
    minimumWidth: 1100
    minimumHeight: 760
    visible: true
    title: uiText.text("app/title")
    color: UiTheme.pageBackground
    palette.window: UiTheme.panelBackground
    palette.windowText: UiTheme.textPrimary
    palette.base: UiTheme.controlBackground
    palette.text: UiTheme.textPrimary
    palette.button: UiTheme.controlBackground
    palette.buttonText: UiTheme.textPrimary
    palette.highlight: UiTheme.primary
    palette.highlightedText: UiTheme.textPrimary
    font.pixelSize: UiTheme.bodyFontSize + UiTypography.contentFontDelta

    property url replacementDestination
    readonly property var snapshotItems: recovery.state.snapshots || []
    readonly property var selectedSnapshot: recovery.state.snapshotIndex >= 0
        && recovery.state.snapshotIndex < snapshotItems.length ? snapshotItems[recovery.state.snapshotIndex] : null

    Connections {
        target: recovery
        function onReplacementRequested(destination) {
            root.replacementDestination = destination
            replacementDialog.open()
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 24
        spacing: 16

        RowLayout {
            Layout.fillWidth: true
            ColumnLayout {
                Layout.fillWidth: true
                AppLabel {
                    text: uiText.text("app/title")
                    font.pixelSize: 24 + UiTypography.headerFontDelta
                    font.weight: Font.DemiBold
                    color: UiTheme.textPrimary
                }
                AppLabel { text: uiText.text("app/subtitle"); color: UiTheme.textMuted; font.pixelSize: 11 + UiTypography.headerFontDelta }
            }
            ColumnLayout {
                AppLabel { text: uiText.text("appearance/actionHelp"); color: UiTheme.textMuted }
                AppButton { text: uiText.text("actions/appearance"); compact: true; onClicked: appearance.open() }
            }
        }
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: sourceSummary.implicitHeight + 24
            radius: UiTheme.controlRadius
            color: UiTheme.panelBackground
            border.color: UiTheme.panelBorder

            RowLayout {
                id: sourceSummary

                anchors.left: parent.left
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                anchors.margins: 14
                spacing: 16
                AppLabel { text: uiText.text("source/snapshot"); color: UiTheme.textMuted }
                AppLabel {
                    Layout.fillWidth: true
                    text: root.selectedSnapshot ? root.selectedSnapshot.name + "  ·  " + (root.selectedSnapshot.timestamp || "")
                        : uiText.text("source/noSnapshot")
                    color: UiTheme.textPrimary
                    elide: Text.ElideRight
                    wrapMode: Text.NoWrap
                }
                AppLabel { text: uiText.text("source/readOnly"); color: UiTheme.success }
                AppButton { text: uiText.text("actions/details"); compact: true; enabled: root.selectedSnapshot !== null; onClicked: details.open() }
            }
        }
        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 16
            SourcePanel {
                Layout.preferredWidth: 310 + UiTypography.navigationFontDelta * 8
                Layout.fillHeight: true
                onConfigureRequested: connection.configure()
            }
            FileWorkspace {
                Layout.fillWidth: true
                Layout.fillHeight: true
                onSaveRequested: saveDialog.open()
            }
        }
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: resultColumn.implicitHeight + 28
            radius: UiTheme.controlRadius
            color: UiTheme.panelBackground
            border.color: recovery.state.error ? UiTheme.error : UiTheme.panelBorder

            ColumnLayout {
                id: resultColumn

                anchors.left: parent.left
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                anchors.margins: 14
                spacing: 6
                RowLayout {
                    Layout.fillWidth: true
                    AppLabel {
                        Layout.fillWidth: true
                        text: uiText.text(recovery.state.stage)
                        color: recovery.state.stage === "status/saved" ? UiTheme.success : UiTheme.textPrimary
                    }
                    AppButton {
                        visible: recovery.state.busy
                        text: uiText.text("actions/cancel")
                        compact: true
                        onClicked: recovery.cancel()
                    }
                    AppButton {
                        visible: !!recovery.state.output
                        text: uiText.text("actions/reveal")
                        compact: true
                        Accessible.name: uiText.text("workspace/reveal")
                        onClicked: recovery.revealOutput()
                    }
                }
                AppLabel { Layout.fillWidth: true; visible: !!recovery.state.error; text: recovery.state.error || ""; color: UiTheme.error }
                AppLabel { Layout.fillWidth: true; visible: !!recovery.state.output; text: recovery.state.output || ""; elide: Text.ElideMiddle }
                ProgressBar {
                    Layout.fillWidth: true
                    visible: recovery.state.busy
                    indeterminate: recovery.state.progress < 0
                    value: recovery.state.progress
                }
            }
        }
    }

    ConnectionDialog { id: connection }
    FileDialog {
        id: saveDialog

        title: uiText.text("workspace/saveTitle")
        fileMode: FileDialog.SaveFile
        options: FileDialog.DontConfirmOverwrite
        currentFolder: StandardPaths.writableLocation(StandardPaths.DocumentsLocation)
        onAccepted: recovery.save(selectedFile)
    }
    Dialog {
        id: replacementDialog

        anchors.centerIn: Overlay.overlay
        width: Math.min(560, root.width - 48)
        modal: true
        title: uiText.text("workspace/replaceTitle")
        contentItem: ColumnLayout {
            AppLabel { Layout.fillWidth: true; text: uiText.format("workspace/replaceHelp", [root.replacementDestination.toString()]) }
            RowLayout {
                Layout.alignment: Qt.AlignRight
                AppButton { text: uiText.text("actions/cancel"); onClicked: replacementDialog.close() }
                AppButton {
                    text: uiText.text("actions/replace")
                    tone: "danger"
                    onClicked: {
                        replacementDialog.close()
                        recovery.save(root.replacementDestination, true)
                    }
                }
            }
        }
    }
    Dialog {
        id: appearance

        anchors.centerIn: Overlay.overlay
        width: Math.min(760, root.width - 48)
        title: uiText.text("fontSettings/title")
        modal: true
        contentItem: FontSizeSettingsPanel { fontSettings: UiTypography }
    }
    Dialog {
        id: details

        anchors.centerIn: Overlay.overlay
        width: Math.min(760, root.width - 48)
        title: uiText.text("source/detailsTitle")
        modal: true
        contentItem: ColumnLayout {
            AppLabel { Layout.fillWidth: true; text: uiText.text("source/identityHelp"); color: UiTheme.textMuted }
            ScrollView {
                Layout.fillWidth: true
                Layout.preferredHeight: 240
                TextArea {
                    readOnly: true
                    selectByMouse: true
                    textFormat: TextEdit.PlainText
                    text: root.selectedSnapshot ? uiText.format("source/identityFormat", [
                        root.selectedSnapshot.source.fsid, root.selectedSnapshot.source.poolId,
                        root.selectedSnapshot.source.imageId, root.selectedSnapshot.source.snapshotId,
                        recovery.state.identity, recovery.state.configuration]) : ""
                    color: UiTheme.textPrimary
                    font.pixelSize: 12 + UiTypography.contentFontDelta
                    wrapMode: TextEdit.WrapAnywhere
                }
            }
        }
    }
}
