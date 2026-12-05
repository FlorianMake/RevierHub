import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: huntingAreasSettingsPage

    required property var mainWindow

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
            anchors.bottomMargin: 64
            clip: true
            contentWidth: availableWidth

            ColumnLayout {
                id: settingsColumn
                width: settingsScrollView.availableWidth
                spacing: 5

                Label {
                    text: "Hunting areas"
                    font.bold: true
                }

                Button {
                    text: mainWindow.drawingArea ? "Drawing area" : "Draw area"
                    enabled: !mainWindow.drawingArea && !mainWindow.editingArea
                    Layout.fillWidth: true
                    onClicked: mainWindow.beginDrawing()
                }

                Repeater {
                    model: mainWindow.huntingAreas

                    delegate: ColumnLayout {
                        required property var modelData
                        required property int index
                        width: settingsScrollView.availableWidth
                        spacing: 2

                        Rectangle {
                            Layout.fillWidth: true
                            Layout.preferredHeight: areaColumn.implicitHeight + 16
                            color: index % 2 === 0 ? "#EEF5EF" : "#EAF0F5"
                            radius: 8
                            border.color: "#9EAEA6"
                            border.width: 1

                            ColumnLayout {
                                id: areaColumn
                                anchors.fill: parent
                                anchors.margins: 8
                                spacing: 2

                                Label {
                                    text: modelData.name
                                    font.bold: true
                                }

                                RowLayout {
                                    Layout.fillWidth: true
                                    spacing: 4

                                    CheckBox {
                                        text: "Show"
                                        checked: mainWindow.isAreaVisible(modelData.id)
                                        onToggled: mainWindow.setAreaVisible(modelData.id, checked)
                                    }

                                    RadioButton {
                                        text: "Primary"
                                        checked: mainWindow.primaryAreaId === modelData.id
                                        enabled: mainWindow.isAreaVisible(modelData.id)
                                        onClicked: mainWindow.setPrimaryArea(modelData.id)
                                    }

                                    Item {
                                        Layout.fillWidth: true
                                    }
                                }

                                RowLayout {
                                    Layout.fillWidth: true
                                    spacing: 4

                                    Button {
                                        text: "Edit"
                                        Layout.fillWidth: true
                                        onClicked: mainWindow.beginEditing(modelData)
                                    }

                                    Button {
                                        text: "Delete"
                                        Layout.fillWidth: true
                                        onClicked: mainWindow.removeArea(modelData.id)
                                    }
                                }
                            }
                        }
                    }
                }

            }
        }

        Button {
            id: huntingAreasBackButton

            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            anchors.leftMargin: 16
            anchors.rightMargin: 16
            anchors.bottomMargin: 16
            text: "Back"
            onClicked: huntingAreasSettingsPage.closeRequested()
        }
    }
}
