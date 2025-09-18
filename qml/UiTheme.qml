pragma Singleton

import QtQuick

QtObject {
    readonly property color primary: "#316FB3"
    readonly property color primaryHover: "#397FC6"
    readonly property color primaryPressed: "#285F9F"
    readonly property color primaryBorder: "#4A8DD5"
    readonly property color focusRing: "#6AAEFF"
    readonly property color dangerBackground: "#4B252E"
    readonly property color folderText: "#9BC7F2"
    readonly property color pageBackground: "#080B10"
    readonly property color panelBackground: "#0F161E"
    readonly property color taskBackground: "#111B25"
    readonly property color panelBorder: "#203040"
    readonly property color taskBorder: "#1D2936"
    readonly property color textPrimary: "#F3F7FB"
    readonly property color textSecondary: "#DDE7F1"
    readonly property color textMuted: "#8493A3"
    readonly property color textSubtle: "#657487"
    readonly property color success: "#9BCDB3"
    readonly property color warning: "#F0B95A"
    readonly property color error: "#D7A2A9"
    readonly property color controlBackground: "#151F2A"
    readonly property color controlBackgroundHover: "#1B2835"
    readonly property color controlBackgroundPressed: "#111923"
    readonly property color controlBackgroundDisabled: "#101720"
    readonly property color controlSelected: "#172735"
    readonly property color controlBorder: "#283A4C"
    readonly property color controlBorderHover: "#324A61"
    readonly property color controlBorderFocus: "#36506A"
    readonly property color controlText: "#D8E3EE"
    readonly property color controlTextDisabled: "#657487"
    readonly property color controlIndicator: "#8493A3"
    readonly property color controlIndicatorDisabled: "#526170"
    readonly property color comboPopupBackground: "#111923"
    readonly property color comboPopupBorder: "#30475B"

    readonly property int borderWidth: 1
    readonly property int panelRadius: 14
    readonly property int taskRadius: 10
    readonly property int panelPadding: 22
    readonly property int taskPadding: 12
    readonly property int sectionSpacing: 14
    readonly property int compactSpacing: 3
    readonly property int controlSpacing: 8
    readonly property int rowSpacing: 10
    readonly property int titleFontSize: 18
    readonly property int bodyFontSize: 11
    readonly property int captionFontSize: 10
    readonly property int controlHeight: 34
    readonly property int compactControlHeight: 30
    readonly property int controlRadius: 8
    readonly property int comboPopupMaximumHeight: 320
    readonly property int effortControlWidth: 180
}
