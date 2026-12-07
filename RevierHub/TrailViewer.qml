import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtLocation
import QtPositioning
import QtQuick.Dialogs
import "traildensity.js" as TrailDensity

ApplicationWindow {
    id: window
    visible: true
    width: 1280
    height: 800
    title: "RevierHub Trail Viewer"

    Plugin {
        id: mapPlugin
        name: "osm"
        PluginParameter {
            name: "osm.mapping.providersrepository.disabled"
            value: true
        }
        PluginParameter {
            name: "osm.mapping.custom.host"
            value: "https://tile.openstreetmap.org/"
        }
    }

    Dialog {
        id: trailSettings
        title: "Trail settings"
        modal: true
        standardButtons: Dialog.Close
        anchors.centerIn: parent

        contentItem: ColumnLayout {
            spacing: 12

            Label {
                text: "Completed sessions are used for repeated-area calculation."
                wrapMode: Text.WordWrap
                Layout.preferredWidth: 340
            }

            RowLayout {
                Layout.fillWidth: true

                Label {
                    text: "Minimum track points"
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                }

                SpinBox {
                    from: 1
                    to: 1000000
                    editable: true
                    value: viewerModel.minimumPoints
                    onValueModified: viewerModel.minimumPoints = value
                }
            }

            TrailDensitySettings {
                Layout.fillWidth: true
                clusterSize: viewerModel.clusterSizeMeters
                minimumSessions: viewerModel.minimumClusterSessions
                connectionDistance: window.trailConnectionDistanceMeters
                onClusterSizeEdited: viewerModel.clusterSize = value
                onMinimumSessionsEdited: viewerModel.minimumClusterSessions = value
                onConnectionDistanceEdited:
                    window.trailConnectionDistanceMeters = value
            }

            Button {
                text: viewerModel.recalculationNeeded
                      ? "Recalculate repeated areas"
                      : "Repeated areas are up to date"
                enabled: viewerModel.recalculationNeeded
                Layout.fillWidth: true
                onClicked: viewerModel.recalculateClusters()
            }
        }
    }

    Map {
        id: map
        anchors.fill: parent
        plugin: mapPlugin
        center: viewerModel.focusCoordinate.isValid
                ? viewerModel.focusCoordinate
                : QtPositioning.coordinate(51.1657, 10.4515)
        zoomLevel: viewerModel.focusCoordinate.isValid ? 15 : 5

        PinchHandler {
            id: pinchHandler
            target: null
            property var startCoordinate

            onActiveChanged: {
                if (active)
                    startCoordinate = map.toCoordinate(centroid.position, false)
            }

            onScaleChanged: function(delta) {
                map.zoomLevel += Math.log2(delta)
                map.alignCoordinateToPoint(startCoordinate, centroid.position)
            }
        }

        WheelHandler {
            id: wheelHandler
            acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad

            onWheel: function(event) {
                var coordinate = map.toCoordinate(point.position)
                map.zoomLevel += event.angleDelta.y / 120
                map.alignCoordinateToPoint(coordinate, point.position)
            }
        }

        DragHandler {
            id: dragHandler
            target: null
            onTranslationChanged: function(delta) {
                map.pan(-delta.x, -delta.y)
            }
        }

        MapItemView {
            model: viewerModel
            delegate: MapPolyline {
                required property var points
                required property bool selected
                path: points
                line.width: selected ? 4 : 2
                line.color: selected ? "#009E75" : "#7C858C"
                opacity: selected ? 1 : 0.35
                visible: points.length >= 2
            }
        }

        MapItemView {
            model: window.trailDensityLines
            visible: window.showHeatmap
            delegate: MapPolyline {
                required property var modelData
                path: modelData.path
                line.color: TrailDensity.densityColor(modelData.category)
                line.width: 6
                opacity: 0.55
            }
        }
    }

    Button {
        id: recenterButton
        anchors.right: parent.right
        anchors.bottom: zoomSlider.top
        anchors.rightMargin: 16
        anchors.bottomMargin: 8
        text: "Recenter"
        enabled: viewerModel.focusCoordinate.isValid
        onClicked: recenterOnTrail()
    }

    Slider {
        id: zoomSlider
        anchors.right: parent.right
        anchors.verticalCenter: parent.verticalCenter
        anchors.rightMargin: 20
        orientation: Qt.Vertical
        from: map.minimumZoomLevel
        to: map.maximumZoomLevel
        value: map.zoomLevel
        height: 180
        onMoved: map.zoomLevel = value
    }

    Button {
        anchors.right: parent.right
        anchors.top: zoomSlider.bottom
        anchors.rightMargin: 16
        anchors.topMargin: 8
        text: "+"
        width: 44
        onClicked: map.zoomLevel = Math.min(map.maximumZoomLevel, map.zoomLevel + 1)
    }

    Button {
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.rightMargin: 16
        anchors.topMargin: 16
        text: "-"
        width: 44
        onClicked: map.zoomLevel = Math.max(map.minimumZoomLevel, map.zoomLevel - 1)
    }

    Rectangle {
        anchors.left: parent.left
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        width: 360
        color: "#F4F0E6"
        opacity: 0.97

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 16
            spacing: 10

            Label {
                text: "Trail Viewer"
                font.pixelSize: 24
                font.bold: true
                color: "#26352B"
            }

            CheckBox {
                text: "Show repeated areas"
                checked: window.showHeatmap
                onToggled: window.showHeatmap = checked
            }

            Button {
                text: "Load track export"
                Layout.fillWidth: true
                onClicked: fileDialog.open()
            }

            Button {
                text: "Trail settings"
                Layout.fillWidth: true
                onClicked: trailSettings.open()
            }

            Label {
                text: viewerModel.trackCount + " tracks visible (minimum "
                      + viewerModel.minimumPoints + " points)"
                color: "#4A4A4A"
                Layout.fillWidth: true
            }

            Label { text: "From (local time)" }
            TextField {
                id: fromField
                Layout.fillWidth: true
                placeholderText: "YYYY-MM-DD HH:MM"
            }

            Label { text: "Till (local time)" }
            TextField {
                id: tillField
                Layout.fillWidth: true
                placeholderText: "YYYY-MM-DD HH:MM"
            }

            RowLayout {
                Layout.fillWidth: true
                Button {
                    text: "Apply dates"
                    onClicked: viewerModel.setDateRange(fromField.text, tillField.text)
                }
                Button {
                    text: "Select all"
                    onClicked: viewerModel.selectAll(true)
                }
                Button {
                    text: "Clear"
                    onClicked: viewerModel.selectAll(false)
                }
            }

            Label {
                text: "Tracks"
                font.bold: true
                color: "#26352B"
            }

            ListView {
                id: trackList
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                model: viewerModel
                delegate: CheckBox {
                    required property string label
                    required property int pointCount
                    required property bool selected
                    required property int index
                    width: trackList.width
                    checked: selected
                    text: label + " (" + pointCount + " points)"
                    onToggled: viewerModel.setSelected(index, checked)
                }
            }

            Label {
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                color: "#B3261E"
                text: viewerModelError
                visible: text.length > 0
            }
        }
    }

    property string viewerModelError: ""
    property bool showHeatmap: true
    property int trailConnectionDistanceMeters: 65
    property var trailDensityLines: []

    FileDialog {
        id: fileDialog
        title: "Open RevierHub track export"
        fileMode: FileDialog.OpenFile
        nameFilters: ["Track exports (*.json)", "JSON files (*.json)", "All files (*)"]
        onAccepted: viewerModel.loadFile(selectedFile)
    }

    function recenterOnTrail() {
        if (!viewerModel.focusCoordinate.isValid)
            return
        map.center = viewerModel.focusCoordinate
        map.zoomLevel = 15
    }

    function trailDensityCoordinate(latitude, longitude) {
        return QtPositioning.coordinate(latitude, longitude)
    }

    function updateTrailDensityLines() {
        trailDensityLines = TrailDensity.buildLines(
                    viewerModel.clusters,
                    trailConnectionDistanceMeters,
                    trailDensityCoordinate)
    }

    Connections {
        target: viewerModel
        function onClustersChanged() {
            window.updateTrailDensityLines()
        }

        function onFocusCoordinateChanged() {
            if (viewerModel.focusCoordinate.isValid)
                recenterOnTrail()
        }

        function onLoadError(message) {
            window.viewerModelError = message
        }
    }

    Component.onCompleted: updateTrailDensityLines()
}
