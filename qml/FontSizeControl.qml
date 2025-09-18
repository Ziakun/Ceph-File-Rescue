import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root

    required property string title
    required property string description
    required property string valueText
    required property string decreaseAccessibleName
    required property string increaseAccessibleName
    property bool decreaseEnabled: true
    property bool increaseEnabled: true

    signal decreaseRequested()
    signal increaseRequested()

    implicitHeight: Math.max(54, labels.implicitHeight)

    RowLayout {
        anchors.fill: parent
        spacing: 12

        ColumnLayout {
            id: labels

            Layout.fillWidth: true
            spacing: 3

            Label {
                Layout.fillWidth: true
                text: root.title
                color: UiTheme.textSecondary
                font.pixelSize: Math.max(1, 13 + UiTypography.contentFontDelta)
                font.weight: Font.DemiBold
                wrapMode: Text.WordWrap
            }

            Label {
                Layout.fillWidth: true
                text: root.description
                color: UiTheme.textMuted
                font.pixelSize: Math.max(1, 10 + UiTypography.contentFontDelta)
                wrapMode: Text.WordWrap
            }
        }

        Label {
            Layout.preferredWidth: 98
            text: root.valueText
            color: UiTheme.textSecondary
            font.pixelSize: Math.max(1, 11 + UiTypography.contentFontDelta)
            horizontalAlignment: Text.AlignRight
        }

        AppButton {
            Layout.preferredWidth: 38
            text: "−"
            compact: true
            enabled: root.decreaseEnabled
            Accessible.name: root.decreaseAccessibleName
            ToolTip.visible: hovered
            ToolTip.text: root.decreaseAccessibleName
            ToolTip.delay: 500
            onClicked: root.decreaseRequested()
        }

        AppButton {
            Layout.preferredWidth: 38
            text: "+"
            compact: true
            enabled: root.increaseEnabled
            Accessible.name: root.increaseAccessibleName
            ToolTip.visible: hovered
            ToolTip.text: root.increaseAccessibleName
            ToolTip.delay: 500
            onClicked: root.increaseRequested()
        }
    }
}
