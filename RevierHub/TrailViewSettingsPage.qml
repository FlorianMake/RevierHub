import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: trailViewSettingsPage

    required property var mainWindow
    required property var viewSettings
    required property var databaseManager

    signal closeRequested()

    Rectangle {
        anchors.centerIn: parent
        width: Math.min(parent.width - 60, 420)
        height: Math.min(parent.height - 60, 620)
        radius: 12
        color: "#E6F3EDE0"
        border.color: "#8066584A"
        border.width: 1

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 16
            spacing: 10

            Label {
                text: "Trail view settings"
                font.bold: true
                font.pixelSize: 20
            }

            Switch {
                text: "Show trail view"
                checked: viewSettings.showTrailView
                onToggled: viewSettings.showTrailView = checked
            }

            Label {
                text: "Completed sessions are used. The active session is excluded."
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }

            RowLayout {
                Layout.fillWidth: true

                Label {
                    text: "Cluster size (m)"
                    Layout.fillWidth: true
                }

                SpinBox {
                    from: 5
                    to: 500
                    editable: true
                    value: databaseManager.trailClusterSizeMeters
                    onValueModified: databaseManager.trailClusterSizeMeters = value
                }
            }

            RowLayout {
                Layout.fillWidth: true

                Label {
                    text: "Minimum sessions"
                    Layout.fillWidth: true
                }

                SpinBox {
                    from: 1
                    to: 1000
                    editable: true
                    value: databaseManager.trailMinimumSessions
                    onValueModified: databaseManager.trailMinimumSessions = value
                }
            }

            RowLayout {
                Layout.fillWidth: true

                Label {
                    text: "Maximum neighbor distance (m)"
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                }

                SpinBox {
                    from: 5
                    to: 500
                    editable: true
                    value: viewSettings.trailConnectionDistanceMeters
                    onValueModified:
                        viewSettings.trailConnectionDistanceMeters = value
                }
            }

            Label {
                text: "Each cell connects to its two nearest neighbors within this distance."
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }

            Button {
                text: databaseManager.trailCalculationRunning
                      ? "Calculating..."
                      : "Recalculate trail view"
                enabled: databaseManager.trailRecalculationNeeded
                         && !databaseManager.trailCalculationRunning
                Layout.fillWidth: true
                onClicked: databaseManager.recalculateTrailDensity()
            }

            Label {
                visible: databaseManager.trailCalculationRunning
                text: "The trail view is being updated in the background."
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }

            Item {
                Layout.fillHeight: true
            }

            Button {
                text: "Back"
                Layout.fillWidth: true
                onClicked: trailViewSettingsPage.closeRequested()
            }
        }
    }
}
