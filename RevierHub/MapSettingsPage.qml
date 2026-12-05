import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: mapSettingsPage

    required property var mainWindow
    required property var viewSettings
    required property var databaseManager

    signal closeRequested()
    property string exportMessage: ""

    Rectangle {
        id: settingsPanel
        x: 30
        y: 30
        width: Math.min(parent.width - 60, 420)
        height: Math.min(parent.height - 60, 700)
        radius: 12
        color: "#E6F3EDE0"
        border.color: "#8066584A"
        border.width: 1

        ScrollView {
            id: settingsScrollView
            anchors.fill: parent
            anchors.margins: 16
            anchors.bottomMargin: 64
            clip: true
            contentWidth: availableWidth

            ScrollBar.vertical: ScrollBar {
                id: settingsScrollBar

                policy: settingsScrollView.contentItem.contentHeight
                        > settingsScrollView.height
                    ? ScrollBar.AlwaysOn
                    : ScrollBar.AlwaysOff
                width: 28
                topPadding: 36
                bottomPadding: 36
                z: 3

                background: Rectangle {
                    implicitWidth: 24
                    radius: width / 2
                    color: "#9066584A"
                }

                contentItem: Rectangle {
                    implicitWidth: 20
                    radius: width / 2
                    color: "#E05B684E"
                    border.color: "#F0E6F3E0"
                    border.width: 2
                }
            }

            ColumnLayout {
                id: settingsColumn
                width: settingsScrollView.availableWidth
                spacing: 8

                Label {
                    text: "Map settings"
                    font.bold: true
                }

                RowLayout {
                    Layout.fillWidth: true

                    Label {
                        text: "Map style"
                    }

                    ComboBox {
                        id: mapStyleComboBox

                        Layout.fillWidth: true
                        Layout.preferredHeight: 48

                        model: ["Satellite", "Hunting", "Sepia"]
                        currentIndex: mainWindow.mapStyle
                        onActivated: mainWindow.updateStyle(currentIndex)
                    }
                }

                Label {
                    visible: mainWindow.mapStyle === 1
                    text: "Hunting map details"
                    font.bold: true
                }

                Switch {
                    visible: mainWindow.mapStyle === 1
                    text: "Show street names"
                    checked: mainWindow.showStreetNames
                    onToggled: viewSettings.showStreetNames = checked
                }

                Switch {
                    visible: mainWindow.mapStyle === 1
                    text: "Show contour lines"
                    checked: mainWindow.showContourLines
                    onToggled: viewSettings.showContourLines = checked
                }

                Switch {
                    text: "Show information overlay"
                    checked: mainWindow.showWeatherOverlay
                    onToggled: viewSettings.showWeatherOverlay = checked
                }

                Button {
                    text: "Export tracks"
                    Layout.fillWidth: true
                    onClicked: {
                        var exportPath = databaseManager.exportTracks()
                        if (exportPath.length > 0) {
                            if (Qt.platform.os !== "android") {
                                mapSettingsPage.exportMessage =
                                    "The track export is ready."
                                exportDialog.open()
                            }
                        } else {
                            mapSettingsPage.exportMessage =
                                databaseManager.lastExportError
                            exportDialog.open()
                        }
                    }
                }

            }

        }

        Button {
            id: scrollUpButton

            visible: settingsScrollView.contentItem.contentHeight
                    > settingsScrollView.height
            width: 32
            height: 32
            anchors.right: settingsScrollView.right
            anchors.top: settingsScrollView.top
            z: 2
            text: "\u25B2"
            onClicked: {
                settingsScrollView.contentItem.contentY = Math.max(
                    0,
                    settingsScrollView.contentItem.contentY
                        - settingsScrollView.height * 0.8)
            }
        }

        Button {
            id: scrollDownButton

            visible: scrollUpButton.visible
            width: 32
            height: 32
            anchors.right: settingsScrollView.right
            anchors.bottom: settingsScrollView.bottom
            z: 2
            text: "\u25BC"
            onClicked: {
                var maximumContentY = Math.max(
                    0,
                    settingsScrollView.contentItem.contentHeight
                        - settingsScrollView.height)
                settingsScrollView.contentItem.contentY = Math.min(
                    maximumContentY,
                    settingsScrollView.contentItem.contentY
                        + settingsScrollView.height * 0.8)
            }
        }

        Button {
            id: mapBackButton

            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            anchors.leftMargin: 16
            anchors.rightMargin: 16
            anchors.bottomMargin: 16
            text: "Back"
            onClicked: mapSettingsPage.closeRequested()
        }
    }

    Dialog {
        id: exportDialog
        title: "Export tracks"
        modal: true
        anchors.centerIn: parent

        contentItem: ColumnLayout {
            spacing: 12

            Label {
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                text: mapSettingsPage.exportMessage
            }

            Button {
                Layout.alignment: Qt.AlignRight
                text: "OK"
                onClicked: exportDialog.close()
            }
        }
    }
}
