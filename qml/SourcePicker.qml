import QtQuick
import QtQuick.Layouts

ColumnLayout {
    id: root

    required property string title
    required property var items
    required property int selectedIndex
    property bool searchable: false
    property string extraKey: ""
    readonly property var visibleItems: {
        const result = []
        const query = search.text.toLowerCase()

        for (let index = 0; index < items.length; ++index) {
            if (!query.length || items[index].name.toLowerCase().includes(query))
                result.push({ "index": index, "name": items[index].name
                    + (extraKey && items[index][extraKey] ? "  ·  " + items[index][extraKey] : "") })
        }

        return result
    }

    signal selected(int index)

    spacing: 6

    AppLabel {
        text: root.title
        font.pixelSize: UiTheme.bodyFontSize + UiTypography.navigationFontDelta
    }
    AppTextField {
        id: search

        Layout.fillWidth: true
        visible: root.searchable
        placeholderText: uiText.text("source/search")
        Accessible.name: root.title + " " + placeholderText
    }
    AppComboBox {
        Layout.fillWidth: true
        model: root.visibleItems
        textRole: "name"
        currentIndex: root.visibleItems.findIndex(function(entry) { return entry.index === root.selectedIndex })
        displayText: root.selectedIndex >= 0 && root.selectedIndex < root.items.length
            ? root.items[root.selectedIndex].name : uiText.text("source/choose")
        onActivated: function(index) { root.selected(root.visibleItems[index].index) }
        Accessible.name: root.title
    }
}
