import QtQuick
import QtQuick.Controls

ComboBox {
    id: control

    property bool compact: false
    readonly property int controlFontSize:
        Math.max(1,
                 (compact ? UiTheme.captionFontSize : UiTheme.bodyFontSize)
                 + UiTypography.contentFontDelta)

    implicitWidth: 150
    implicitHeight: compact ? UiTheme.compactControlHeight : UiTheme.controlHeight
    leftPadding: 10
    rightPadding: 30
    topPadding: 0
    bottomPadding: 0
    hoverEnabled: true
    focusPolicy: Qt.StrongFocus
    font.pixelSize: controlFontSize
    Accessible.name: currentText

    contentItem: Text {
        text: control.displayText
        color: control.enabled ? UiTheme.controlText : UiTheme.controlTextDisabled
        font: control.font
        verticalAlignment: Text.AlignVCenter
        horizontalAlignment: Text.AlignLeft
        elide: Text.ElideRight
    }

    indicator: Text {
        x: control.width - width - 10
        y: (control.height - height) / 2
        text: "▾"
        color: control.enabled ? UiTheme.controlIndicator : UiTheme.controlIndicatorDisabled
        font.pixelSize: Math.max(1, UiTheme.captionFontSize + UiTypography.contentFontDelta)
        verticalAlignment: Text.AlignVCenter
        horizontalAlignment: Text.AlignHCenter
    }

    background: Rectangle {
        radius: UiTheme.controlRadius
        color: !control.enabled
               ? UiTheme.controlBackgroundDisabled
               : control.down
                 ? UiTheme.controlBackgroundPressed
                 : control.hovered
                   ? UiTheme.controlBackgroundHover
                   : UiTheme.controlBackground
        border.width: UiTheme.borderWidth
        border.color: control.activeFocus
                      ? UiTheme.controlBorderFocus
                      : control.hovered
                        ? UiTheme.controlBorderHover
                        : UiTheme.controlBorder
    }

    delegate: ItemDelegate {
        id: optionDelegate

        required property int index

        width: ListView.view ? ListView.view.width : control.width
        implicitHeight: control.compact
                        ? UiTheme.compactControlHeight
                        : UiTheme.controlHeight
        hoverEnabled: true
        highlighted: control.highlightedIndex === index
        text: control.textAt(index)
        Accessible.name: text
        Accessible.checked: control.currentIndex === index

        contentItem: Text {
            text: optionDelegate.text
            color: optionDelegate.enabled
                   ? UiTheme.controlText
                   : UiTheme.controlTextDisabled
            font: control.font
            verticalAlignment: Text.AlignVCenter
            horizontalAlignment: Text.AlignLeft
            elide: Text.ElideRight
        }

        background: Rectangle {
            radius: Math.max(0, UiTheme.controlRadius - 2)
            color: optionDelegate.down
                   ? UiTheme.controlBackgroundPressed
                   : control.currentIndex === optionDelegate.index
                     ? UiTheme.controlSelected
                     : optionDelegate.hovered || optionDelegate.highlighted
                       ? UiTheme.controlBackgroundHover
                       : "transparent"
        }
    }

    popup: Popup {
        y: control.height + 4
        width: control.width
        padding: 4
        implicitHeight: Math.min(contentItem.implicitHeight + topPadding + bottomPadding,
                                 UiTheme.comboPopupMaximumHeight)
        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutsideParent

        contentItem: ListView {
            clip: true
            implicitHeight: contentHeight
            model: control.popup.visible ? control.delegateModel : null
            currentIndex: control.highlightedIndex
            boundsBehavior: Flickable.StopAtBounds

            ScrollIndicator.vertical: ScrollIndicator { }
        }

        background: Rectangle {
            radius: UiTheme.controlRadius
            color: UiTheme.comboPopupBackground
            border.width: UiTheme.borderWidth
            border.color: UiTheme.comboPopupBorder
        }
    }

    HoverHandler {
        cursorShape: control.enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
    }
}
