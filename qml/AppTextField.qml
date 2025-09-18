import QtQuick
import QtQuick.Controls

TextField {
    id: control

    implicitHeight: Math.max(UiTheme.controlHeight, font.pixelSize + 20)
    color: UiTheme.textPrimary
    placeholderTextColor: UiTheme.textSubtle
    selectionColor: UiTheme.controlSelected
    selectedTextColor: UiTheme.textPrimary
    font.pixelSize: UiTheme.bodyFontSize + UiTypography.contentFontDelta
    leftPadding: 10
    rightPadding: 10
    selectByMouse: true
    background: Rectangle {
        radius: UiTheme.controlRadius
        color: UiTheme.controlBackground
        border.width: 1
        border.color: control.activeFocus ? UiTheme.controlBorderFocus : UiTheme.controlBorder
    }
}
