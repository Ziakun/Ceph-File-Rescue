import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: root

    signal saveRequested()

    color: UiTheme.taskBackground
    radius: UiTheme.panelRadius
    border.color: UiTheme.panelBorder

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 18
        spacing: 12

        AppLabel {
            Layout.fillWidth: true
            text: uiText.text("workspace/title")
            font.pixelSize: 16 + UiTypography.headerFontDelta
            color: UiTheme.textPrimary
            font.weight: Font.DemiBold
        }
        AppLabel { Layout.fillWidth: true; text: uiText.text("workspace/pathHelp"); color: UiTheme.textMuted }
        RowLayout {
            Layout.fillWidth: true
            AppButton {
                text: uiText.text("actions/back")
                compact: true
                enabled: recovery.state.mounted && recovery.state.canBack && !recovery.state.busy
                onClicked: recovery.back()
            }
            AppButton {
                text: uiText.text("actions/up")
                compact: true
                enabled: recovery.state.mounted && !recovery.state.busy
                onClicked: recovery.up()
            }
            AppTextField {
                Layout.fillWidth: true
                text: recovery.state.path
                enabled: recovery.state.mounted && !recovery.state.busy
                Accessible.name: uiText.text("workspace/pathHelp")
                onAccepted: recovery.navigate(text)
            }
        }
        AppTextField {
            Layout.fillWidth: true
            placeholderText: uiText.text("workspace/filter")
            Accessible.name: placeholderText
            enabled: recovery.state.mounted
            onTextChanged: recovery.setFilter(text)
        }
        RowLayout {
            Layout.fillWidth: true
            AppLabel { Layout.fillWidth: true; text: uiText.text("workspace/name"); color: UiTheme.textMuted }
            AppLabel { Layout.preferredWidth: 90; text: uiText.text("workspace/size"); color: UiTheme.textMuted }
            AppLabel { Layout.preferredWidth: 150; text: uiText.text("workspace/modified"); color: UiTheme.textMuted }
            AppLabel { Layout.preferredWidth: 80; text: uiText.text("workspace/type"); color: UiTheme.textMuted }
        }
        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: 80
            color: UiTheme.pageBackground
            radius: UiTheme.controlRadius
            border.color: UiTheme.taskBorder

            ListView {
                id: listing

                anchors.fill: parent
                anchors.margins: 6
                clip: true
                model: recovery.files
                boundsBehavior: Flickable.StopAtBounds
                ScrollBar.vertical: ScrollBar {}
                keyNavigationEnabled: true
                focus: true
                onCurrentIndexChanged: {
                    if (activeFocus && currentIndex >= 0)
                        recovery.selectFile(currentIndex)
                }
                Keys.onReturnPressed: recovery.activateFile(currentIndex)
                delegate: ItemDelegate {
                    id: row

                    required property int index
                    required property string name
                    required property string size
                    required property string modified
                    required property string type
                    required property string path

                    width: listing.width
                    height: Math.max(38, 28 + UiTypography.contentFontDelta * 2)
                    enabled: !recovery.state.busy
                    Accessible.name: name
                    onClicked: {
                        listing.currentIndex = index
                        recovery.selectFile(index)
                    }
                    onDoubleClicked: recovery.activateFile(index)
                    background: Rectangle {
                        radius: 5
                        color: recovery.state.selected && recovery.state.selected.path === row.path
                            ? UiTheme.controlSelected : row.hovered ? UiTheme.controlBackgroundHover : "transparent"
                        border.width: row.activeFocus ? 1 : 0
                        border.color: UiTheme.focusRing
                    }
                    contentItem: RowLayout {
                        spacing: 10
                        AppLabel {
                            Layout.fillWidth: true
                            text: row.name
                            color: row.type === "directory" ? UiTheme.folderText : UiTheme.textPrimary
                            elide: Text.ElideRight
                            wrapMode: Text.NoWrap
                        }
                        AppLabel { Layout.preferredWidth: 90; text: row.type === "file" ? row.size : ""; elide: Text.ElideRight }
                        AppLabel { Layout.preferredWidth: 150; text: row.modified; elide: Text.ElideRight; wrapMode: Text.NoWrap }
                        AppLabel { Layout.preferredWidth: 80; text: uiText.text("types/" + row.type); elide: Text.ElideRight }
                    }
                }
            }
            Column {
                anchors.centerIn: parent
                width: Math.min(parent.width - 64, 460)
                visible: listing.count === 0
                spacing: 12

                AppLabel {
                    width: parent.width
                    text: recovery.state.mounted ? uiText.text("workspace/noMatchingFiles") : uiText.text("workspace/emptyTitle")
                    horizontalAlignment: Text.AlignHCenter
                    font.pixelSize: 18 + UiTypography.contentFontDelta
                }
                AppLabel {
                    width: parent.width
                    text: recovery.state.mounted ? uiText.text("workspace/filterHelp") : uiText.text("workspace/emptyDescription")
                    horizontalAlignment: Text.AlignHCenter
                    color: UiTheme.textMuted
                }
            }
        }
        RowLayout {
            Layout.fillWidth: true
            ColumnLayout {
                Layout.fillWidth: true
                AppLabel {
                    Layout.fillWidth: true
                    text: recovery.state.selected && recovery.state.selected.name
                        ? recovery.state.selected.name : uiText.text("workspace/noSelection")
                    color: UiTheme.textPrimary
                    elide: Text.ElideRight
                    wrapMode: Text.NoWrap
                }
                AppLabel { Layout.fillWidth: true; text: uiText.text("workspace/saveHelp"); color: UiTheme.textMuted }
            }
            AppButton {
                text: uiText.text("actions/save")
                tone: "primary"
                enabled: !!recovery.state.selected && recovery.state.selected.type === "file" && !recovery.state.busy
                Accessible.name: uiText.text("workspace/saveTitle")
                onClicked: root.saveRequested()
            }
        }
        AppLabel { text: uiText.text("workspace/preview"); font.weight: Font.DemiBold }
        Rectangle {
            Layout.fillWidth: true
            Layout.minimumHeight: 60
            Layout.preferredHeight: Math.max(60, Math.min(140, root.height * 0.18))
            color: UiTheme.pageBackground
            radius: UiTheme.controlRadius
            border.color: UiTheme.taskBorder

            ScrollView {
                anchors.fill: parent
                anchors.margins: 10
                clip: true
                TextArea {
                    readOnly: true
                    selectByMouse: true
                    text: recovery.state.preview || ""
                    textFormat: TextEdit.PlainText
                    color: UiTheme.textSecondary
                    font.family: "monospace"
                    font.pixelSize: 11 + UiTypography.contentFontDelta
                    wrapMode: TextEdit.WrapAnywhere
                    background: null
                }
            }
        }
        AppLabel { Layout.fillWidth: true; visible: text.length > 0; text: recovery.state.previewNote || ""; color: UiTheme.warning }
    }
}
