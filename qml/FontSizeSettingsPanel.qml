import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: root

    required property var fontSettings

    implicitHeight: contentColumn.implicitHeight + 44
    radius: 14
    color: UiTheme.panelBackground
    border.width: 1
    border.color: UiTheme.panelBorder

    function t(key) {
        uiText.revision
        return uiText.text(key)
    }

    function tf(key, args) {
        uiText.revision
        return uiText.format(key, args)
    }

    function offsetText(value) {
        if (value === 0)
            return root.t("fontSettings/defaultSize")

        const formattedValue = value > 0 ? "+" + String(value) : String(value)

        return root.tf("fontSettings/sizeOffset", [formattedValue])
    }

    function decreaseName(regionName) {
        return root.tf("fontSettings/decrease", [regionName])
    }

    function increaseName(regionName) {
        return root.tf("fontSettings/increase", [regionName])
    }

    ColumnLayout {
        id: contentColumn

        anchors.fill: parent
        anchors.margins: 22
        spacing: 10

        Label {
            Layout.fillWidth: true
            text: root.t("fontSettings/title")
            color: UiTheme.textPrimary
            font.pixelSize: Math.max(1, 18 + UiTypography.contentFontDelta)
            font.weight: Font.DemiBold
        }

        Label {
            Layout.fillWidth: true
            Layout.maximumWidth: 820
            text: root.t("fontSettings/description")
            color: UiTheme.textMuted
            font.pixelSize: Math.max(1, 11 + UiTypography.contentFontDelta)
            wrapMode: Text.WordWrap
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 1
            color: UiTheme.taskBorder
        }

        FontSizeControl {
            Layout.fillWidth: true
            title: root.t("fontSettings/navigationTitle")
            description: root.t("fontSettings/navigationDescription")
            valueText: root.offsetText(root.fontSettings.navigationFontDelta)
            decreaseAccessibleName: root.decreaseName(title)
            increaseAccessibleName: root.increaseName(title)
            decreaseEnabled: root.fontSettings.navigationFontDelta
                             > root.fontSettings.minimumFontDelta
            increaseEnabled: root.fontSettings.navigationFontDelta
                             < root.fontSettings.maximumFontDelta
            onDecreaseRequested: root.fontSettings.decreaseNavigationFont()
            onIncreaseRequested: root.fontSettings.increaseNavigationFont()
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 1
            color: UiTheme.taskBorder
        }

        FontSizeControl {
            Layout.fillWidth: true
            title: root.t("fontSettings/headerTitle")
            description: root.t("fontSettings/headerDescription")
            valueText: root.offsetText(root.fontSettings.headerFontDelta)
            decreaseAccessibleName: root.decreaseName(title)
            increaseAccessibleName: root.increaseName(title)
            decreaseEnabled: root.fontSettings.headerFontDelta
                             > root.fontSettings.minimumFontDelta
            increaseEnabled: root.fontSettings.headerFontDelta
                             < root.fontSettings.maximumFontDelta
            onDecreaseRequested: root.fontSettings.decreaseHeaderFont()
            onIncreaseRequested: root.fontSettings.increaseHeaderFont()
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 1
            color: UiTheme.taskBorder
        }

        FontSizeControl {
            Layout.fillWidth: true
            title: root.t("fontSettings/contentTitle")
            description: root.t("fontSettings/contentDescription")
            valueText: root.offsetText(root.fontSettings.contentFontDelta)
            decreaseAccessibleName: root.decreaseName(title)
            increaseAccessibleName: root.increaseName(title)
            decreaseEnabled: root.fontSettings.contentFontDelta
                             > root.fontSettings.minimumFontDelta
            increaseEnabled: root.fontSettings.contentFontDelta
                             < root.fontSettings.maximumFontDelta
            onDecreaseRequested: root.fontSettings.decreaseContentFont()
            onIncreaseRequested: root.fontSettings.increaseContentFont()
        }
    }
}
