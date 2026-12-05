import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: settingsForm

    required property int clusterSize
    required property int minimumSessions
    required property int connectionDistance

    signal clusterSizeEdited(int value)
    signal minimumSessionsEdited(int value)
    signal connectionDistanceEdited(int value)

    implicitHeight: content.implicitHeight

    ColumnLayout {
        id: content
        anchors.left: parent.left
        anchors.right: parent.right
        spacing: 10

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
                value: settingsForm.clusterSize
                onValueModified: settingsForm.clusterSizeEdited(value)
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
                value: settingsForm.minimumSessions
                onValueModified: settingsForm.minimumSessionsEdited(value)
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
                value: settingsForm.connectionDistance
                onValueModified: settingsForm.connectionDistanceEdited(value)
            }
        }

        Label {
            text: "Each cell connects to its two nearest neighbors within this distance."
            wrapMode: Text.WordWrap
            Layout.fillWidth: true
        }
    }
}
