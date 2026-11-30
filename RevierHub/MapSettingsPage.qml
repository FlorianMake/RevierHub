import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: mapSettingsPage

    required property var mainWindow
    required property var viewSettings

    signal closeRequested()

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
            clip: true
            contentWidth: availableWidth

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

                Label {
                    text: "Distance rings"
                    font.bold: true
                }

                Switch {
                    text: "Show distance rings"
                    checked: mainWindow.showDistanceRings
                    onToggled: viewSettings.showDistanceRings = checked
                }

                GridLayout {
                    visible: mainWindow.showDistanceRings
                    Layout.fillWidth: true
                    columns: 3

                    CheckBox {
                        text: "40 m"
                        checked: mainWindow.showDistanceRing40
                        onToggled: viewSettings.showDistanceRing40 = checked
                    }

                    CheckBox {
                        text: "50 m"
                        checked: mainWindow.showDistanceRing50
                        onToggled: viewSettings.showDistanceRing50 = checked
                    }

                    CheckBox {
                        text: "75 m"
                        checked: mainWindow.showDistanceRing75
                        onToggled: viewSettings.showDistanceRing75 = checked
                    }

                    CheckBox {
                        text: "100 m"
                        checked: mainWindow.showDistanceRing100
                        onToggled: viewSettings.showDistanceRing100 = checked
                    }

                    CheckBox {
                        text: "150 m"
                        checked: mainWindow.showDistanceRing150
                        onToggled: viewSettings.showDistanceRing150 = checked
                    }

                    CheckBox {
                        text: "200 m"
                        checked: mainWindow.showDistanceRing200
                        onToggled: viewSettings.showDistanceRing200 = checked
                    }

                    CheckBox {
                        text: "300 m"
                        checked: mainWindow.showDistanceRing300
                        onToggled: viewSettings.showDistanceRing300 = checked
                    }

                    CheckBox {
                        text: "500 m"
                        checked: mainWindow.showDistanceRing500
                        onToggled: viewSettings.showDistanceRing500 = checked
                    }
                }

                Switch {
                    text: "Show information overlay"
                    checked: mainWindow.showWeatherOverlay
                    onToggled: viewSettings.showWeatherOverlay = checked
                }

                Label {
                    text: "Position indicators"
                    font.bold: true
                }

                Switch {
                    text: "Show field of view"
                    checked: mainWindow.showFieldOfView
                    onToggled: viewSettings.showFieldOfView = checked
                }

                Switch {
                    text: "Show wind indicator"
                    checked: mainWindow.showWindIndicator
                    onToggled: viewSettings.showWindIndicator = checked
                }

                Button {
                    text: "Back"
                    Layout.fillWidth: true
                    onClicked: mapSettingsPage.closeRequested()
                }
            }
        }
    }
}
