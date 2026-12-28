import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Frame {
    id: root
    required property var window
    property string title: "Diagnostics & recovery"
    property string subtitle: "Detailed queue, cache, playback, and accessibility status"
    property bool expanded: false
    default property alias content: bodyColumn.data

    Layout.fillWidth: true
    padding: 0
    background: Rectangle {
        color: window.activeSurface
        border.color: window.activeBorder
        border.width: 1
        radius: 8
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        Button {
            id: toggleButton
            objectName: root.objectName + "Toggle"
            Layout.fillWidth: true
            implicitHeight: 40
            flat: true
            activeFocusOnTab: true
            Accessible.name: root.title + (root.expanded ? ", expanded" : ", collapsed")
            Accessible.role: Accessible.Button
            Accessible.description: "Expand or collapse " + root.title.toLowerCase()
            onClicked: root.expanded = !root.expanded
            background: Rectangle {
                color: toggleButton.hovered ? window.activeSurfaceRaised : "transparent"
                radius: 8
            }
            contentItem: RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 14
                anchors.rightMargin: 14
                spacing: 10
                Label {
                    text: root.expanded ? "\u25be" : "\u25b8"
                    color: window.activeAccent
                    font.pixelSize: 13
                    font.bold: true
                }
                Label {
                    text: root.title
                    color: window.activeFg
                    font.pixelSize: 13
                    font.weight: Font.DemiBold
                }
                Label {
                    text: root.subtitle
                    color: window.activeMuted
                    font.pixelSize: 11
                    elide: Text.ElideRight
                    Layout.fillWidth: true
                    visible: !window.compactWindow
                }
                Label {
                    text: root.expanded ? "Hide" : "Show"
                    color: window.activeAccent
                    font.pixelSize: 11
                    font.weight: Font.Medium
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            height: 1
            color: window.activeBorder
            visible: root.expanded
        }

        // Keep children instantiated in the QML object tree even when collapsed
        // so accessibility shortcuts and contract tests always resolve every control.
        Item {
            Layout.fillWidth: true
            Layout.preferredHeight: root.expanded ? bodyColumn.implicitHeight + 24 : 0
            clip: true
            visible: root.expanded
            ColumnLayout {
                id: bodyColumn
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.top: parent.top
                anchors.margins: 12
                spacing: 10
            }
        }
    }
}
