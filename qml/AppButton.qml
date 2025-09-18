import QtQuick
import QtQuick.Controls

Button {
    id: control

    property string tone: "secondary"
    property bool compact: false

    implicitHeight: Math.max(compact ? 34 : 40, contentItem.implicitHeight + 18)
    leftPadding: compact ? 13 : 17
    rightPadding: compact ? 13 : 17
    hoverEnabled: true
    focusPolicy: Qt.StrongFocus
    background: Rectangle {
        radius: UiTheme.controlRadius
        color: !control.enabled ? UiTheme.controlBackgroundDisabled
            : control.tone === "primary" ? (control.pressed ? UiTheme.primaryPressed
                : control.hovered ? UiTheme.primaryHover : UiTheme.primary)
            : control.tone === "danger" ? UiTheme.dangerBackground
            : control.pressed ? UiTheme.controlBackgroundPressed
            : control.hovered ? UiTheme.controlBackgroundHover : UiTheme.controlBackground
        border.width: 1
        border.color: control.activeFocus ? UiTheme.focusRing
            : control.tone === "primary" ? UiTheme.primaryBorder : UiTheme.controlBorder

        Behavior on color { ColorAnimation { duration: 110 } }
    }
    contentItem: Text {
        text: control.text
        textFormat: Text.PlainText
        color: !control.enabled ? UiTheme.controlTextDisabled : UiTheme.textPrimary
        font.pixelSize: (control.compact ? 11 : 12) + UiTypography.contentFontDelta
        font.weight: control.tone === "primary" ? Font.DemiBold : Font.Medium
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
    }
}
