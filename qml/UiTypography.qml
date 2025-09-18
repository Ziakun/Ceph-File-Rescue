pragma Singleton

import QtQml

QtObject {
    // uiFontSettings is injected by the application before the QML module loads.
    // qmllint disable unqualified
    readonly property var settings: uiFontSettings
    // qmllint enable unqualified
    readonly property int navigationFontDelta: settings.navigationFontDelta
    readonly property int headerFontDelta: settings.headerFontDelta
    readonly property int contentFontDelta: settings.contentFontDelta
    readonly property int minimumFontDelta: settings.minimumFontDelta
    readonly property int maximumFontDelta: settings.maximumFontDelta

    function decreaseNavigationFont() {
        settings.decreaseNavigationFont()
    }

    function increaseNavigationFont() {
        settings.increaseNavigationFont()
    }

    function decreaseHeaderFont() {
        settings.decreaseHeaderFont()
    }

    function increaseHeaderFont() {
        settings.increaseHeaderFont()
    }

    function decreaseContentFont() {
        settings.decreaseContentFont()
    }

    function increaseContentFont() {
        settings.increaseContentFont()
    }
}
