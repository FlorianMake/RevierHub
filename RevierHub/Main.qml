import QtQuick
import QtQuick.Controls
import QtLocation
import QtPositioning
import QtQuick.Layouts
import QtCore

// import "menues"


ApplicationWindow {
    id:mainWindow
    visible: true
    property bool isPortrait: Screen.orientation === Qt.PortraitOrientation
                              || Screen.orientation === Qt.InvertedPortraitOrientation
    width: isPortrait ? Math.min(Screen.width, Screen.height)
                      : Math.max(Screen.width, Screen.height)
    height: isPortrait ? Math.max(Screen.width, Screen.height)
                       : Math.min(Screen.width, Screen.height)



    SettingsMenu {
        id: settingsMenu
        onCloseRequested: menuStack.pop()
        onMapSettingsRequested: menuStack.push(mapSettingsPage)
        onPositionIndicatorsRequested: menuStack.push(positionIndicatorsSettingsPage)
        onHuntingAreasRequested: menuStack.push(huntingAreasSettingsPage)
        onTrailViewSettingsRequested: menuStack.push(trailViewSettingsPage)
    }

    MapSettingsPage {
        id: mapSettingsPage
        mainWindow: mainWindow
        viewSettings: viewSettings
        databaseManager: database
        onCloseRequested: menuStack.pop()
    }

    PositionIndicatorsSettingsPage {
        id: positionIndicatorsSettingsPage
        mainWindow: mainWindow
        viewSettings: viewSettings
        onCloseRequested: menuStack.pop()
    }

    HuntingAreasSettingsPage {
        id: huntingAreasSettingsPage
        mainWindow: mainWindow
        onCloseRequested: menuStack.pop()
    }

    TrailViewSettingsPage {
        id: trailViewSettingsPage
        mainWindow: mainWindow
        viewSettings: viewSettings
        databaseManager: database
        onCloseRequested: menuStack.pop()
    }

    //MainMenue {
    //    id: mainMenue
    //}
    Image {
        id: mainMenue

        x:30
        y:30

        width: 40
        height: 60

        source: "qrc:/qt/qml/RevierHub/Resources/Menue_draft.png"

        MouseArea {
            anchors.fill: parent
            onClicked: {
                menuStack.push(settingsMenu)
            }
        }
    }



    Settings {
        id: viewSettings
        category: "view"
        property int mapStyle: 0
        property bool showDistanceRings: true
        property bool showDistanceRing40: false
        property bool showDistanceRing50: false
        property bool showDistanceRing75: false
        property bool showDistanceRing100: true
        property bool showDistanceRing150: false
        property bool showDistanceRing200: true
        property bool showDistanceRing300: false
        property bool showDistanceRing500: false
        property bool showWeatherOverlay: true
        property bool showFieldOfView: true
        property bool showWindIndicator: true
        property bool showTrailView: false
        property int trailConnectionDistanceMeters: 65
        property bool showContourLines: false
        property bool showStreetNames: true
        property real mapZoomLevel: 18
        property bool hasLastMapPosition: false
        property real lastMapLatitude: 0
        property real lastMapLongitude: 0
        property bool repositioningEnabled: true
        property var visibleHuntingAreaIds: []
        property int primaryHuntingAreaId: -1
    }

    property int mapStyle: viewSettings.mapStyle
    property bool showDistanceRings: viewSettings.showDistanceRings
    property bool showDistanceRing40: viewSettings.showDistanceRing40
    property bool showDistanceRing50: viewSettings.showDistanceRing50
    property bool showDistanceRing75: viewSettings.showDistanceRing75
    property bool showDistanceRing100: viewSettings.showDistanceRing100
    property bool showDistanceRing150: viewSettings.showDistanceRing150
    property bool showDistanceRing200: viewSettings.showDistanceRing200
    property bool showDistanceRing300: viewSettings.showDistanceRing300
    property bool showDistanceRing500: viewSettings.showDistanceRing500
    property bool showWeatherOverlay: viewSettings.showWeatherOverlay
    property bool showFieldOfView: viewSettings.showFieldOfView
    property bool showWindIndicator: viewSettings.showWindIndicator
    property bool showTrailView: viewSettings.showTrailView
    property int trailConnectionDistanceMeters:
        viewSettings.trailConnectionDistanceMeters
    property bool showContourLines: viewSettings.showContourLines
    property bool showStreetNames: viewSettings.showStreetNames
    property var huntingAreas: []
    property int primaryAreaId: viewSettings.primaryHuntingAreaId
    property bool drawingArea: false
    property bool drawingMapNavigation: false
    property bool editingArea: false
    property bool editingMapNavigation: false
    property bool areaInteractionActive: drawingArea || editingArea
    property int selectedAreaId: -1
    property int draftAreaId: -1
    property var draftAreaPoints: []
    property var editedAreaPoints: []
    property int draggedVertexIndex: -1
    property var draggedVertexCoordinate: null
    property bool draggedVertexOverTrash: false
    property bool addingEditedVertex: false
    property int areaSettingsRevision: 0
    property int minimumDraftPointDistance: 50
    property var trailDensityCells: database.trailDensityCells()
    property var trailDensityLines: []
    onMapStyleChanged: applyMapStyle()
    onShowContourLinesChanged: applyMapStyle()
    onShowStreetNamesChanged: applyMapStyle()
    onPrimaryAreaIdChanged: viewSettings.primaryHuntingAreaId = primaryAreaId

    function reloadHuntingAreas() {
        var storedAreas = database.huntingAreas()
        var completedAreas = []
        var savedDraft = null
        for (var areaIndex = 0; areaIndex < storedAreas.length; ++areaIndex) {
            if (storedAreas[areaIndex].isDraft)
                savedDraft = storedAreas[areaIndex]
            else
                completedAreas.push(storedAreas[areaIndex])
        }
        huntingAreas = completedAreas
        var knownIds = []
        for (var i = 0; i < huntingAreas.length; ++i)
            knownIds.push(huntingAreas[i].id)
        var visible = []
        for (var j = 0; j < viewSettings.visibleHuntingAreaIds.length; ++j) {
            var id = Number(viewSettings.visibleHuntingAreaIds[j])
            if (knownIds.indexOf(id) !== -1)
                visible.push(id)
        }
        viewSettings.visibleHuntingAreaIds = visible
        if (primaryAreaId !== -1 && knownIds.indexOf(primaryAreaId) === -1)
            primaryAreaId = -1
        if (!drawingArea && savedDraft) {
            draftAreaId = savedDraft.id
            draftAreaPoints = savedDraft.points.slice()
            areaNameInput.text = savedDraft.name
            drawingArea = true
            drawingMapNavigation = false
            viewSettings.repositioningEnabled = false
        }
        areaSettingsRevision++
    }

    function isAreaVisible(areaId) {
        return viewSettings.visibleHuntingAreaIds.indexOf(areaId) !== -1
    }

    function setAreaVisible(areaId, visible) {
        var ids = viewSettings.visibleHuntingAreaIds.slice()
        var index = ids.indexOf(areaId)
        if (visible && index === -1)
            ids.push(areaId)
        else if (!visible && index !== -1)
            ids.splice(index, 1)
        viewSettings.visibleHuntingAreaIds = ids
        if (!visible && primaryAreaId === areaId)
            primaryAreaId = -1
        areaSettingsRevision++
    }

    function setPrimaryArea(areaId) {
        if (!isAreaVisible(areaId))
            setAreaVisible(areaId, true)
        primaryAreaId = areaId
        areaSettingsRevision++
    }

    function resetDraggedVertexState() {
        draggedVertexIndex = -1
        draggedVertexCoordinate = null
        draggedVertexOverTrash = false
    }

    function beginDrawing() {
        draftAreaId = database.createHuntingAreaDraft("Unfinished hunting area")
        if (draftAreaId < 0)
            return
        while (menuStack.depth > 1)
            menuStack.pop()
        resetDraggedVertexState()
        drawingArea = true
        editingArea = false
        editingMapNavigation = false
        selectedAreaId = -1
        draftAreaPoints = []
        drawingMapNavigation = false
        viewSettings.repositioningEnabled = false
    }

    function addDrawingPoint(coordinate) {
        if (!drawingArea || drawingMapNavigation)
            return

        if (draftAreaPoints.length > 0) {
            var previousPosition = map.fromCoordinate(
                        draftAreaPoints[draftAreaPoints.length - 1])
            var currentPosition = map.fromCoordinate(coordinate)
            var distance = Math.hypot(
                        currentPosition.x - previousPosition.x,
                        currentPosition.y - previousPosition.y)
            if (distance < minimumDraftPointDistance)
                return
        }

        var points = draftAreaPoints.slice()
        points.push(coordinate)
        if (database.updateHuntingAreaDraftVertices(draftAreaId, points))
            draftAreaPoints = points
    }

    function undoDrawingPoint() {
        if (!drawingArea || draftAreaPoints.length === 0)
            return
        var points = draftAreaPoints.slice()
        points.pop()
        if (database.updateHuntingAreaDraftVertices(draftAreaId, points))
            draftAreaPoints = points
    }

    function moveDraftPoint(index, coordinate) {
        if (!drawingArea || index < 0 || index >= draftAreaPoints.length)
            return
        var points = draftAreaPoints.slice()
        points[index] = coordinate
        if (database.updateHuntingAreaDraftVertices(draftAreaId, points))
            draftAreaPoints = points
    }

    function insertPoint(points, afterIndex, coordinate) {
        var nextIndex = (afterIndex + 1) % points.length
        var currentPosition = map.fromCoordinate(coordinate)
        var beforePosition = map.fromCoordinate(points[afterIndex])
        var nextPosition = map.fromCoordinate(points[nextIndex])
        if (Math.hypot(currentPosition.x - beforePosition.x,
                       currentPosition.y - beforePosition.y) < minimumDraftPointDistance
                || Math.hypot(currentPosition.x - nextPosition.x,
                              currentPosition.y - nextPosition.y) < minimumDraftPointDistance)
            return points
        var updated = points.slice()
        updated.splice(afterIndex + 1, 0, coordinate)
        return updated
    }

    function edgeHandles(points) {
        var handles = []
        for (var index = 0; index < points.length; ++index) {
            var next = points[(index + 1) % points.length]
            handles.push({
                afterIndex: index,
                coordinate: QtPositioning.coordinate(
                    (points[index].latitude + next.latitude) / 2,
                    (points[index].longitude + next.longitude) / 2)
            })
        }
        return handles
    }

    function insertDraftPoint(afterIndex, coordinate) {
        var points = insertPoint(draftAreaPoints, afterIndex, coordinate)
        if (database.updateHuntingAreaDraftVertices(draftAreaId, points))
            draftAreaPoints = points
    }

    function finishDrawing() {
        if (draftAreaPoints.length < 3)
            return
        if (!database.finishHuntingAreaDraft(
                    draftAreaId, areaNameInput.text, draftAreaPoints))
            return
        setAreaVisible(draftAreaId, true)
        if (primaryAreaId === -1)
            primaryAreaId = draftAreaId
        areaNameInput.text = ""
        draftAreaPoints = []
        draftAreaId = -1
        drawingArea = false
        drawingMapNavigation = false
        resetDraggedVertexState()
        reloadHuntingAreas()
    }

    function cancelDrawing() {
        if (draftAreaId >= 0)
            database.deleteHuntingArea(draftAreaId)
        areaNameInput.text = ""
        draftAreaPoints = []
        draftAreaId = -1
        drawingArea = false
        drawingMapNavigation = false
        resetDraggedVertexState()
    }

    function beginEditing(area) {
        while (menuStack.depth > 1)
            menuStack.pop()
        resetDraggedVertexState()
        selectedAreaId = area.id
        editedAreaPoints = area.points.slice()
        drawingArea = false
        editingArea = true
        editingMapNavigation = false
        addingEditedVertex = false
        viewSettings.repositioningEnabled = false
    }

    function moveEditedPoint(index, coordinate) {
        if (!editingArea || index < 0 || index >= editedAreaPoints.length)
            return
        if (!coordinate.isValid)
            return
        var points = editedAreaPoints.slice()
        points[index] = coordinate
        editedAreaPoints = points
    }

    function removeEditedPoint(index) {
        if (!editingArea || index < 0 || index >= editedAreaPoints.length
                || editedAreaPoints.length <= 3)
            return
        var points = editedAreaPoints.slice()
        points.splice(index, 1)
        editedAreaPoints = points
    }

    function insertEditedPoint(afterIndex, coordinate) {
        editedAreaPoints = insertPoint(editedAreaPoints, afterIndex, coordinate)
        addingEditedVertex = false
    }

    function saveEdit() {
        if (database.updateHuntingAreaVertices(selectedAreaId, editedAreaPoints)) {
            editingArea = false
            editingMapNavigation = false
            addingEditedVertex = false
            selectedAreaId = -1
            editedAreaPoints = []
            resetDraggedVertexState()
        }
    }

    function cancelEdit() {
        editingArea = false
        editingMapNavigation = false
        addingEditedVertex = false
        selectedAreaId = -1
        editedAreaPoints = []
        resetDraggedVertexState()
    }

    function removeArea(areaId) {
        if (!database.deleteHuntingArea(areaId))
            return
        setAreaVisible(areaId, false)
        if (selectedAreaId === areaId)
            cancelEdit()
    }

    Plugin {
        id: mapPlugin
        name: "maplibre"
        PluginParameter {
            name: "maplibre.map.styles"
            value: "https://api.maptiler.com/maps/satellite/style.json?key="
                 + mapTilerApiKey + ","
                 + huntingStyleUrls.join(",") + ","
                 + "https://tiles.openfreemap.org/styles/liberty"
        }
    }

    Map {
        id: map
        anchors.fill: parent
        plugin: mapPlugin
        zoomLevel: Math.max(11, Math.min(19, viewSettings.mapZoomLevel))
        bearing: 0
        property bool hasDeviceHeading: liveLocation.hasGpsLock
                                        && isFinite(liveLocation.heading)
        property real windFlowDirection: (weather.windDirection + 180) % 360
        property real windArrowLength: Math.min(110,
                                                Math.max(40, weather.windSpeed * 2.5))
        property bool showWindArrow: weather.available && hasDeviceHeading
                                       && mainWindow.showWindIndicator

        onSupportedMapTypesChanged: mainWindow.applyMapStyle()
        Component.onCompleted: mainWindow.recenterToLastAcceptedPosition()

        MapCircle {
            center: liveLocation.coordinate
            radius: 40
            color: "transparent"
            border.color: "#4A4A4A"
            border.width: 2
            visible: mainWindow.showDistanceRings && mainWindow.showDistanceRing40
        }

        MapCircle {
            center: liveLocation.coordinate
            radius: 50
            color: "transparent"
            border.color: "#4A4A4A"
            border.width: 2
            visible: mainWindow.showDistanceRings && mainWindow.showDistanceRing50
        }

        MapCircle {
            center: liveLocation.coordinate
            radius: 75
            color: "transparent"
            border.color: "#4A4A4A"
            border.width: 2
            visible: mainWindow.showDistanceRings && mainWindow.showDistanceRing75
        }

        MapCircle {
            center: liveLocation.coordinate
            radius: 100
            color: "transparent"
            border.color: "#4A4A4A"
            border.width: 2
            visible: mainWindow.showDistanceRings && mainWindow.showDistanceRing100
        }

        MapCircle {
            center: liveLocation.coordinate
            radius: 150
            color: "transparent"
            border.color: "#4A4A4A"
            border.width: 2
            visible: mainWindow.showDistanceRings && mainWindow.showDistanceRing150
        }

        MapCircle {
            center: liveLocation.coordinate
            radius: 200
            color: "transparent"
            border.color: "#4A4A4A"
            border.width: 2
            visible: mainWindow.showDistanceRings && mainWindow.showDistanceRing200
        }

        MapCircle {
            center: liveLocation.coordinate
            radius: 300
            color: "transparent"
            border.color: "#4A4A4A"
            border.width: 2
            visible: mainWindow.showDistanceRings && mainWindow.showDistanceRing300
        }

        MapCircle {
            center: liveLocation.coordinate
            radius: 500
            color: "transparent"
            border.color: "#4A4A4A"
            border.width: 2
            visible: mainWindow.showDistanceRings && mainWindow.showDistanceRing500
        }

        MapQuickItem {
            coordinate: liveLocation.coordinate.atDistanceAndAzimuth(40, 0)
            anchorPoint.x: distanceLabel40.width / 2
            anchorPoint.y: distanceLabel40.height
            visible: mainWindow.showDistanceRings && mainWindow.showDistanceRing40

            sourceItem: Text {
                id: distanceLabel40
                text: "40 m"
                color: "#4A4A4A"
                font.bold: true
                font.pixelSize: 10
            }
        }

        MapQuickItem {
            coordinate: liveLocation.coordinate.atDistanceAndAzimuth(50, 60)
            anchorPoint.x: distanceLabel50.width / 2
            anchorPoint.y: distanceLabel50.height
            visible: mainWindow.showDistanceRings && mainWindow.showDistanceRing50

            sourceItem: Text {
                id: distanceLabel50
                text: "50 m"
                color: "#4A4A4A"
                font.bold: true
                font.pixelSize: 10
            }
        }

        MapQuickItem {
            coordinate: liveLocation.coordinate.atDistanceAndAzimuth(75, 120)
            anchorPoint.x: distanceLabel75.width / 2
            anchorPoint.y: distanceLabel75.height
            visible: mainWindow.showDistanceRings && mainWindow.showDistanceRing75

            sourceItem: Text {
                id: distanceLabel75
                text: "75 m"
                color: "#4A4A4A"
                font.bold: true
                font.pixelSize: 10
            }
        }

        MapQuickItem {
            coordinate: liveLocation.coordinate.atDistanceAndAzimuth(100, 180)
            anchorPoint.x: distanceLabel100.width / 2
            anchorPoint.y: distanceLabel100.height
            visible: mainWindow.showDistanceRings && mainWindow.showDistanceRing100

            sourceItem: Text {
                id: distanceLabel100
                text: "100 m"
                color: "#4A4A4A"
                font.bold: true
                font.pixelSize: 10
            }
        }

        MapQuickItem {
            coordinate: liveLocation.coordinate.atDistanceAndAzimuth(150, 240)
            anchorPoint.x: distanceLabel150.width / 2
            anchorPoint.y: distanceLabel150.height
            visible: mainWindow.showDistanceRings && mainWindow.showDistanceRing150

            sourceItem: Text {
                id: distanceLabel150
                text: "150 m"
                color: "#4A4A4A"
                font.bold: true
                font.pixelSize: 10
            }
        }

        MapQuickItem {
            coordinate: liveLocation.coordinate.atDistanceAndAzimuth(200, 300)
            anchorPoint.x: distanceLabel200.width / 2
            anchorPoint.y: distanceLabel200.height
            visible: mainWindow.showDistanceRings && mainWindow.showDistanceRing200

            sourceItem: Text {
                id: distanceLabel200
                text: "200 m"
                color: "#4A4A4A"
                font.bold: true
                font.pixelSize: 10
            }
        }

        MapQuickItem {
            coordinate: liveLocation.coordinate.atDistanceAndAzimuth(300, 270)
            anchorPoint.x: distanceLabel300.width / 2
            anchorPoint.y: distanceLabel300.height
            visible: mainWindow.showDistanceRings && mainWindow.showDistanceRing300

            sourceItem: Text {
                id: distanceLabel300
                text: "300 m"
                color: "#4A4A4A"
                font.bold: true
                font.pixelSize: 10
            }
        }

        MapQuickItem {
            coordinate: liveLocation.coordinate.atDistanceAndAzimuth(500, 315)
            anchorPoint.x: distanceLabel500.width / 2
            anchorPoint.y: distanceLabel500.height
            visible: mainWindow.showDistanceRings && mainWindow.showDistanceRing500

            sourceItem: Text {
                id: distanceLabel500
                text: "500 m"
                color: "#4A4A4A"
                font.bold: true
                font.pixelSize: 10
            }
        }

        MapQuickItem {
            coordinate: liveLocation.coordinate
            anchorPoint.x: 5
            anchorPoint.y: 5

            sourceItem: Rectangle {
                width: 10
                height: 10
                color: "red"
                radius: 5
            }
        }

        MapQuickItem {
            coordinate: liveLocation.coordinate
            anchorPoint.x: windCanvas.width / 2
            anchorPoint.y: windCanvas.height / 2
            visible: map.showWindArrow

            sourceItem: Canvas {
                id: windCanvas
                width: 540
                height: 540
                property real deviceHeading: liveLocation.heading
                property real flowDirection: map.windFlowDirection
                property real arrowLength: map.windArrowLength

                onDeviceHeadingChanged: requestPaint()
                onFlowDirectionChanged: requestPaint()
                onArrowLengthChanged: requestPaint()
                onPaint: {
                    var context = getContext("2d")
                    context.clearRect(0, 0, width, height)
                    context.strokeStyle = "#75A9C6"
                    context.lineCap = "round"
                    context.lineJoin = "round"

                    var center = { x: width / 2, y: height / 2 }
                    function pointFrom(point, angle, distance) {
                        var radians = (angle - 90) * Math.PI / 180
                        return {
                            x: point.x + Math.cos(radians) * distance,
                            y: point.y + Math.sin(radians) * distance
                        }
                    }

                    var tail = pointFrom(
                        center, deviceHeading + 180, arrowLength + 12)
                    var tip = pointFrom(tail, flowDirection, arrowLength)
                    var arrowHeadLength = Math.min(18, arrowLength * 0.25)

                    context.lineWidth = 2.5
                    context.beginPath()
                    context.moveTo(tail.x, tail.y)
                    context.lineTo(tip.x, tip.y)
                    context.moveTo(
                        pointFrom(tip, flowDirection + 150, arrowHeadLength).x,
                        pointFrom(tip, flowDirection + 150, arrowHeadLength).y)
                    context.lineTo(tip.x, tip.y)
                    context.lineTo(
                        pointFrom(tip, flowDirection + 210, arrowHeadLength).x,
                        pointFrom(tip, flowDirection + 210, arrowHeadLength).y)
                    context.stroke()

                }
            }
        }

        MapPolyline {
            line.width: 3
            line.color: "#009E75"
            path: trails.currentTrail
        }

        MapItemView {
            model: mainWindow.showTrailView
                   ? mainWindow.trailDensityLines : []
            delegate: MapPolyline {
                required property var modelData
                path: modelData.path
                line.color: mainWindow.trailDensityColor(modelData.category)
                line.width: 6
                opacity: 0.55
            }
        }

        MapItemView {
            model: mainWindow.huntingAreas
            delegate: MapPolygon {
                required property var modelData
                path: modelData.points
                color: "transparent"
                border.color: "#F57C00"
                border.width: modelData.id === mainWindow.primaryAreaId ? 3 : 2
                visible: {
                    mainWindow.areaSettingsRevision
                    return mainWindow.isAreaVisible(modelData.id)
                           && !(mainWindow.editingArea
                                && modelData.id === mainWindow.selectedAreaId)
                }
            }
        }

        MapPolyline {
            path: mainWindow.draftAreaPoints
            line.color: "#F57C00"
            line.width: 3
            visible: mainWindow.drawingArea && mainWindow.draftAreaPoints.length >= 2
        }

        MapPolygon {
            path: mainWindow.editedAreaPoints
            color: "transparent"
            border.color: "#F57C00"
            border.width: 3
            visible: mainWindow.editingArea
        }

        MapItemView {
            model: mainWindow.drawingArea ? mainWindow.draftAreaPoints
                                          : mainWindow.editingArea
                                            && !mainWindow.editingMapNavigation
                                            ? mainWindow.editedAreaPoints : []

            delegate: MapQuickItem {
                id: vertexHandle
                required property int index
                required property var modelData
                coordinate: modelData
                z: mainWindow.draggedVertexIndex === index ? 100 : 10
                anchorPoint.x: handle.width / 2
                anchorPoint.y: handle.height / 2

                sourceItem: Rectangle {
                    id: handle
                    width: 32
                    height: 32
                    radius: width / 2
                    color: mainWindow.draggedVertexIndex === vertexHandle.index
                           ? "#888888" : "#FF9800"
                    border.color: "white"
                    border.width: 2

                    DragHandler {
                        id: vertexDrag
                        target: null
                        grabPermissions: PointerHandler.TakeOverForbidden
                        onActiveChanged: {
                            if (active) {
                                if (mainWindow.editingArea) {
                                    mainWindow.draggedVertexIndex = vertexHandle.index
                                    mainWindow.draggedVertexCoordinate =
                                            vertexHandle.coordinate
                                    mainWindow.draggedVertexOverTrash = false
                                }
                            } else if (mainWindow.editingArea
                                       && mainWindow.draggedVertexIndex
                                          === vertexHandle.index) {
                                var editedIndex = vertexHandle.index
                                var editedCoordinate =
                                        mainWindow.draggedVertexCoordinate
                                var removeEditedVertex =
                                        mainWindow.draggedVertexOverTrash
                                mainWindow.resetDraggedVertexState()
                                if (removeEditedVertex)
                                    mainWindow.removeEditedPoint(editedIndex)
                                else
                                    mainWindow.moveEditedPoint(
                                                editedIndex, editedCoordinate)
                            }
                        }

                        onCentroidChanged: {
                            if (!active)
                                return
                            var position = map.mapFromItem(
                                        handle,
                                        centroid.position.x,
                                        centroid.position.y)
                            var coordinate = map.toCoordinate(position)
                            if (!coordinate.isValid)
                                return
                            if (mainWindow.drawingArea)
                                mainWindow.moveDraftPoint(vertexHandle.index, coordinate)
                            else if (mainWindow.editingArea) {
                                mainWindow.draggedVertexCoordinate = coordinate
                                if (!mainWindow.editingMapNavigation) {
                                    var trashPosition = map.mapToItem(
                                                vertexTrashZone,
                                                position.x,
                                                position.y)
                                    mainWindow.draggedVertexOverTrash =
                                            trashPosition.x >= 0
                                            && trashPosition.x <= vertexTrashZone.width
                                            && trashPosition.y >= 0
                                            && trashPosition.y <= vertexTrashZone.height
                                } else {
                                    mainWindow.draggedVertexOverTrash = false
                                }
                            }
                        }
                    }
                }
            }
        }

        MapQuickItem {
            coordinate: mainWindow.draggedVertexCoordinate
                       || QtPositioning.coordinate(0, 0)
            anchorPoint.x: draggedHandle.width / 2
            anchorPoint.y: draggedHandle.height / 2
            visible: mainWindow.editingArea
                     && mainWindow.draggedVertexIndex >= 0
                     && mainWindow.draggedVertexCoordinate
                     && mainWindow.draggedVertexCoordinate.isValid

            sourceItem: Rectangle {
                id: draggedHandle
                width: 32
                height: 32
                radius: width / 2
                color: "#888888"
                border.color: "white"
                border.width: 2
                opacity: 0.85
            }
        }

        MapItemView {
            model: mainWindow.drawingArea
                   ? mainWindow.edgeHandles(mainWindow.draftAreaPoints)
                   : mainWindow.editingArea
                     && !mainWindow.editingMapNavigation
                     && mainWindow.addingEditedVertex
                     ? mainWindow.edgeHandles(mainWindow.editedAreaPoints) : []
            visible: mainWindow.draggedVertexIndex < 0

            delegate: MapQuickItem {
                required property var modelData
                coordinate: modelData.coordinate
                anchorPoint.x: addHandle.width / 2
                anchorPoint.y: addHandle.height / 2

                sourceItem: Rectangle {
                    id: addHandle
                    width: 20
                    height: 20
                    radius: width / 2
                    color: "white"
                    border.color: "#F57C00"
                    border.width: 2

                    Text {
                        anchors.centerIn: parent
                        text: "+"
                        color: "#F57C00"
                        font.bold: true
                    }

                    TapHandler {
                        onTapped: {
                            if (mainWindow.drawingArea)
                                mainWindow.insertDraftPoint(
                                    modelData.afterIndex, modelData.coordinate)
                            else
                                mainWindow.insertEditedPoint(
                                    modelData.afterIndex, modelData.coordinate)
                        }
                    }
                }
            }
        }

        TapHandler {
            enabled: mainWindow.drawingArea && !mainWindow.drawingMapNavigation
            onTapped: function(eventPoint) {
                mainWindow.addDrawingPoint(map.toCoordinate(eventPoint.position))
            }
        }

        DragHandler {
            id: drag
            target: null
            enabled: (!mainWindow.editingArea
                      || mainWindow.editingMapNavigation)
                     && (!mainWindow.drawingArea || mainWindow.drawingMapNavigation)
            onTranslationChanged: (delta) => map.pan(-delta.x, -delta.y)
            onActiveChanged: {
                if (active)
                    viewSettings.repositioningEnabled = false
            }
        }

    }

    Rectangle {
        id: weatherOverlay
        z: 10
        visible: mainWindow.showWeatherOverlay
                 && weather.available
        anchors.top: parent.top
        anchors.right: parent.right
        anchors.topMargin: 16
        anchors.rightMargin: parent.width > parent.height ? 80 : 16
        width: weatherColumn.implicitWidth + 24
        height: weatherColumn.implicitHeight + 20
        radius: 8
        color: "#AA202020"

        ColumnLayout {
            id: weatherColumn
            anchors.fill: parent
            anchors.margins: 10
            spacing: 4

            RowLayout {
                visible: weather.available
                spacing: 5

                Label {
                    text: "Sun"
                    color: "white"
                    font.bold: true
                }

                Label {
                    text: weather.dawn + " \u00b7"
                    color: "#B8B8B8"
                    font.pixelSize: 11
                }

                Label {
                    text: weather.sunrise + " - " + weather.sunset
                    color: "white"
                    font.bold: true
                }

                Label {
                    text: "\u00b7 " + weather.dusk
                    color: "#B8B8B8"
                    font.pixelSize: 11
                }
            }

            RowLayout {
                visible: weather.available
                spacing: 8

                Text {
                    text: "\u2191"
                    color: "white"
                    font.pixelSize: Math.min(42, Math.max(20, 20 + weather.windSpeed))
                    rotation: (weather.windDirection + 180) % 360
                    transformOrigin: Item.Center
                }

                Label {
                    text: "Wind (10 m) " + Math.round(weather.windSpeed) + " km/h"
                    color: "white"
                    font.bold: true
                }
            }

            Label {
                visible: weather.available
                text: "Rain " + weather.precipitationProbability + "% \u00b7 "
                      + weather.precipitation.toFixed(1) + " mm"
                color: "white"
            }

            Label {
                visible: weather.available
                text: "Weather: Open-Meteo"
                color: "white"
                opacity: 0.7
                font.pixelSize: 10
            }
        }
    }

    Rectangle {
        id: areaWorkflow
        z: 10
        visible: mainWindow.drawingArea
        anchors.top: parent.top
        anchors.topMargin: 12
        anchors.right: parent.right
        anchors.rightMargin: 12
        width: Math.min(parent.width - 24, 260)
        height: workflowColumn.implicitHeight + 20
        radius: 8
        color: "#EE202020"

        ColumnLayout {
            id: workflowColumn
            anchors.fill: parent
            anchors.margins: 10
            spacing: 6

            Label {
                text: mainWindow.drawingArea
                      ? mainWindow.drawingMapNavigation
                        ? "Move the map, then continue drawing"
                        : "Draw area: tap the map to add vertices"
                      : mainWindow.editingMapNavigation
                        ? "Move the map, then continue editing"
                        : "Edit area: drag vertices to adjust"
                color: "white"
                Layout.fillWidth: true
                wrapMode: Text.Wrap
            }

            TextField {
                id: areaNameInput
                visible: mainWindow.drawingArea
                placeholderText: "Area name"
                color: "#202020"
                placeholderTextColor: "#666666"
                Layout.fillWidth: true
                Layout.preferredHeight: 44

                background: Rectangle {
                    radius: 4
                    color: "white"
                }
            }

            Label {
                visible: mainWindow.drawingArea
                text: mainWindow.draftAreaPoints.length
                      + " vertices (minimum 3) - enter a name, then finish"
                color: "white"
                Layout.fillWidth: true
                wrapMode: Text.Wrap
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 6

                Button {
                    visible: mainWindow.drawingArea || mainWindow.editingArea
                    text: mainWindow.drawingArea
                          ? mainWindow.drawingMapNavigation
                            ? "Continue drawing" : "Move map"
                          : mainWindow.editingMapNavigation
                            ? "Continue editing" : "Move map"
                    Layout.fillWidth: true
                    onClicked: {
                        if (mainWindow.drawingArea)
                            mainWindow.drawingMapNavigation
                                    = !mainWindow.drawingMapNavigation
                        else
                            mainWindow.editingMapNavigation
                                    = !mainWindow.editingMapNavigation
                    }
                }

                Button {
                    visible: mainWindow.drawingArea
                    text: "Undo point"
                    Layout.fillWidth: true
                    enabled: mainWindow.draftAreaPoints.length > 0
                    onClicked: mainWindow.undoDrawingPoint()
                }

                Button {
                    text: "Cancel"
                    Layout.fillWidth: true
                    onClicked: mainWindow.drawingArea
                               ? mainWindow.cancelDrawing()
                               : mainWindow.cancelEdit()
                }

                Button {
                    text: mainWindow.drawingArea ? "Finish" : "Save"
                    Layout.fillWidth: true
                    enabled: mainWindow.drawingArea
                             ? mainWindow.draftAreaPoints.length >= 3
                               && areaNameInput.text.trim().length > 0
                             : mainWindow.editedAreaPoints.length >= 3
                    onClicked: mainWindow.drawingArea
                               ? mainWindow.finishDrawing()
                               : mainWindow.saveEdit()
                }
            }
        }
    }

    Rectangle {
        id: editActionBar
        parent: Overlay.overlay
        z: 12
        visible: mainWindow.editingArea && windowInsets.ready
        anchors.left: parent.left
        anchors.leftMargin: windowInsets.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.bottomMargin: windowInsets.bottom + 15
        height: 84
        color: "transparent"
    }

    Rectangle {
        id: vertexTrashZone
        parent: editActionBar
        visible: mainWindow.editingArea
        x: vertexAddZone.x + vertexAddZone.width
        y: parent.height - height - 10
        width: 48
        height: 60
        radius: 10
        opacity: mainWindow.editingMapNavigation ? 0.45 : 1
        color: mainWindow.draggedVertexOverTrash
               ? "#C62828" : "#6D2C2C"
        border.color: "#FFB0B0"
        border.width: 1

        Rectangle {
            width: 22
            height: 28
            radius: 3
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.top: parent.top
            anchors.topMargin: 18
            color: "#F2F2F2"

            Rectangle {
                width: 28
                height: 4
                radius: 2
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.top: parent.top
                anchors.topMargin: -5
                color: "#F2F2F2"
            }

            Rectangle {
                width: 3
                height: 18
                anchors.centerIn: parent
                color: "#6D2C2C"
            }
        }
    }

    Rectangle {
        id: vertexAddZone
        parent: editActionBar
        visible: mainWindow.editingArea
        x: 16
        y: parent.height - height - 10
        width: 48
        height: 60
        radius: 10
        opacity: mainWindow.editingMapNavigation ? 0.45 : 1
        color: mainWindow.addingEditedVertex ? "#2E7D32" : "#315F3A"
        border.color: "#B8E0BD"
        border.width: 1

        Rectangle {
            width: 28
            height: 8
            radius: 4
            anchors.centerIn: parent
            color: "#F2F2F2"
        }

        Rectangle {
            width: 8
            height: 28
            radius: 4
            anchors.centerIn: parent
            color: "#F2F2F2"
        }

        MouseArea {
            anchors.fill: parent
            enabled: !mainWindow.editingMapNavigation
            onClicked: mainWindow.addingEditedVertex
                      = !mainWindow.addingEditedVertex
        }
    }

    Rectangle {
        id: editNavigationButton
        parent: editActionBar
        visible: mainWindow.editingArea
        x: vertexTrashZone.x + vertexTrashZone.width + 48
        y: (parent.height - height) / 2
        width: 48
        height: 60
        radius: 10
        color: mainWindow.editingMapNavigation ? "#315F3A" : "#4D5963"
        border.color: mainWindow.editingMapNavigation ? "#B8E0BD" : "#C7D0D6"
        border.width: 1

        Rectangle {
            width: 28
            height: 4
            radius: 2
            anchors.centerIn: parent
            color: "#F2F2F2"
        }

        Rectangle {
            width: 14
            height: 4
            radius: 2
            anchors.centerIn: parent
            anchors.horizontalCenterOffset: -11
            rotation: 45
            color: "#F2F2F2"
        }

        Rectangle {
            width: 14
            height: 4
            radius: 2
            anchors.centerIn: parent
            anchors.horizontalCenterOffset: 11
            rotation: -45
            color: "#F2F2F2"
        }

        MouseArea {
            anchors.fill: parent
            onClicked: {
                mainWindow.editingMapNavigation
                        = !mainWindow.editingMapNavigation
                mainWindow.addingEditedVertex = false
            }
        }
    }

    Rectangle {
        id: cancelEditButton
        parent: editActionBar
        visible: mainWindow.editingArea
        x: saveEditButton.x + saveEditButton.width
        y: (parent.height - height) / 2
        width: 48
        height: 60
        radius: 10
        color: "#6D2C2C"
        border.color: "#FFB0B0"
        border.width: 1

        Rectangle {
            width: 28
            height: 4
            radius: 2
            anchors.centerIn: parent
            rotation: 45
            color: "#F2F2F2"
        }

        Rectangle {
            width: 28
            height: 4
            radius: 2
            anchors.centerIn: parent
            rotation: -45
            color: "#F2F2F2"
        }

        MouseArea {
            anchors.fill: parent
            onClicked: mainWindow.cancelEdit()
        }
    }

    Rectangle {
        id: saveEditButton
        parent: editActionBar
        visible: mainWindow.editingArea
        x: editNavigationButton.x + editNavigationButton.width + 48
        y: (parent.height - height) / 2
        width: 48
        height: 60
        radius: 10
        color: mainWindow.editedAreaPoints.length >= 3
               ? "#315F3A" : "#59615B"
        border.color: "#B8E0BD"
        border.width: 1
        opacity: mainWindow.editedAreaPoints.length >= 3 ? 1 : 0.55

        Rectangle {
            width: 24
            height: 28
            radius: 3
            anchors.centerIn: parent
            color: "#F2F2F2"

            Rectangle {
                width: 14
                height: 5
                anchors.top: parent.top
                anchors.topMargin: 4
                anchors.horizontalCenter: parent.horizontalCenter
                color: "#315F3A"
            }

            Rectangle {
                width: 10
                height: 10
                radius: 5
                anchors.bottom: parent.bottom
                anchors.bottomMargin: 4
                anchors.horizontalCenter: parent.horizontalCenter
                color: "#315F3A"
            }
        }

        MouseArea {
            anchors.fill: parent
            enabled: mainWindow.editedAreaPoints.length >= 3
            onClicked: mainWindow.saveEdit()
        }
    }

    Canvas {
        id: fieldOfViewOverlay
        anchors.fill: map
        z: 0
        visible: map.hasDeviceHeading && mainWindow.showFieldOfView
        property real deviceHeading: liveLocation.heading

        onDeviceHeadingChanged: requestPaint()
        onWidthChanged: requestPaint()
        onHeightChanged: requestPaint()
        onVisibleChanged: requestPaint()
        onPaint: {
            var context = getContext("2d")
            context.clearRect(0, 0, width, height)

            var hunterPosition = map.fromCoordinate(liveLocation.coordinate)
            var halfAngle = 45
            function point(angle, distance) {
                var radians = (angle - 90) * Math.PI / 180
                return {
                    x: hunterPosition.x + Math.cos(radians) * distance,
                    y: hunterPosition.y + Math.sin(radians) * distance
                }
            }

            var fillRadius = Math.sqrt(width * width + height * height)
            var fillLeftPoint = point(deviceHeading - halfAngle, fillRadius)
            var fillRightPoint = point(deviceHeading + halfAngle, fillRadius)
            context.fillStyle = "rgba(229, 244, 255, 0.14)"
            context.beginPath()
            context.moveTo(hunterPosition.x, hunterPosition.y)
            context.lineTo(fillLeftPoint.x, fillLeftPoint.y)
            context.lineTo(fillRightPoint.x, fillRightPoint.y)
            context.closePath()
            context.fill()

            function drawBoundary(endPoint) {
                var gradient = context.createLinearGradient(
                    hunterPosition.x, hunterPosition.y, endPoint.x, endPoint.y)
                gradient.addColorStop(0, "rgba(124, 133, 140, 1)")
                gradient.addColorStop(1, "rgba(124, 133, 140, 0.45)")
                context.strokeStyle = gradient
                context.beginPath()
                context.moveTo(hunterPosition.x, hunterPosition.y)
                context.lineTo(endPoint.x, endPoint.y)
                context.stroke()
            }

            context.lineWidth = 2
            context.lineCap = "round"
            drawBoundary(point(deviceHeading - halfAngle, 121))
            drawBoundary(point(deviceHeading + halfAngle, 121))
        }

        Connections {
            target: map

            function onCenterChanged() {
                fieldOfViewOverlay.requestPaint()
            }

            function onZoomLevelChanged() {
                fieldOfViewOverlay.requestPaint()
            }
        }

        Connections {
            target: liveLocation

            function onLocationChanged() {
                fieldOfViewOverlay.requestPaint()
            }
        }
    }

    function updateStyle(styleIndex) {
        viewSettings.mapStyle = styleIndex
    }

    function trailDensityColor(category) {
        var colors = [
            "#B7D7A8",
            "#7FB77E",
            "#4F9D69",
            "#2F6F4E",
            "#174A35"
        ]
        return colors[Math.max(0, Math.min(colors.length - 1, category))]
    }

    function updateTrailDensityLines() {
        var cells = trailDensityCells
        var lines = []
        var seen = {}
        var maximumDistance = trailConnectionDistanceMeters

        for (var i = 0; i < cells.length; ++i) {
            var origin = cells[i]
            var originCoordinate = QtPositioning.coordinate(
                        origin.latitude, origin.longitude)
            var neighbors = []

            for (var j = 0; j < cells.length; ++j) {
                if (i === j)
                    continue

                var neighbor = cells[j]
                var neighborCoordinate = QtPositioning.coordinate(
                            neighbor.latitude, neighbor.longitude)
                var distance = originCoordinate.distanceTo(neighborCoordinate)
                if (distance <= maximumDistance) {
                    neighbors.push({
                        index: j,
                        distance: distance,
                        coordinate: neighborCoordinate,
                        category: neighbor.category
                    })
                }
            }

            neighbors.sort(function(a, b) {
                return a.distance - b.distance
            })

            for (var neighborIndex = 0;
                 neighborIndex < Math.min(2, neighbors.length);
                 ++neighborIndex) {
                var next = neighbors[neighborIndex]
                var firstIndex = Math.min(i, next.index)
                var secondIndex = Math.max(i, next.index)
                var key = firstIndex + ":" + secondIndex
                if (seen[key])
                    continue

                seen[key] = true
                lines.push({
                    path: [originCoordinate, next.coordinate],
                    category: Math.min(origin.category, next.category)
                })
            }
        }

        trailDensityLines = lines
    }

    function applyMapStyle() {
        var mapTypeIndex = mapStyle
        if (mapStyle === 1) {
            if (showStreetNames)
                mapTypeIndex = showContourLines ? 2 : 1
            else
                mapTypeIndex = showContourLines ? 4 : 3
        } else if (mapStyle === 2) {
            mapTypeIndex = 5
        }

        if (mapTypeIndex >= 0 && mapTypeIndex < map.supportedMapTypes.length) {
            var center = map.center
            var zoomLevel = map.zoomLevel
            map.activeMapType = map.supportedMapTypes[mapTypeIndex]
            map.center = center
            viewSettings.mapZoomLevel = zoomLevel
        }
    }

    function recenterToLastAcceptedPosition() {
        if (viewSettings.hasLastMapPosition) {
            map.center = QtPositioning.coordinate(
                        viewSettings.lastMapLatitude,
                        viewSettings.lastMapLongitude)
        } else if (liveLocation.newCenter.isValid) {
            map.center = liveLocation.newCenter
        }
    }

    Connections {
        target: liveLocation

        function onAcceptedPositionChanged(coordinate) {
            viewSettings.lastMapLatitude = coordinate.latitude
            viewSettings.lastMapLongitude = coordinate.longitude
            viewSettings.hasLastMapPosition = true
            if (viewSettings.repositioningEnabled)
                map.center = coordinate
        }
    }

    StackView {
        id: menuStack
        z: 20
        anchors.fill: parent
        initialItem: mainMenue        // <-- object reference now, not "menues/MainMenue.qml"
    }

    Connections {
        target: database
        function onHuntingAreasChanged() {
            mainWindow.reloadHuntingAreas()
        }

        function onTrailDensityReady() {
            mainWindow.trailDensityCells = database.trailDensityCells()
            mainWindow.updateTrailDensityLines()
        }
    }

    Connections {
        target: viewSettings
        function onTrailConnectionDistanceMetersChanged() {
            mainWindow.updateTrailDensityLines()
        }
    }

    Component.onCompleted: {
        reloadHuntingAreas()
        updateTrailDensityLines()
    }

    Item {
        id: mapControls
        parent: Overlay.overlay
        anchors.fill: parent
        visible: menuStack.depth <= 1
                 && !mainWindow.drawingArea

        Item {
            id: repositionButton
            width: 68
            height: 68
            x: 15
            y: 114
            z: 1

            opacity: viewSettings.repositioningEnabled ? 1 : 0.45

            Rectangle {
                width: 3
                height: 48
                anchors.centerIn: parent
                color: "#CC4A4A4A"
            }

            Rectangle {
                width: 48
                height: 3
                anchors.centerIn: parent
                color: "#CC4A4A4A"
            }

            Rectangle {
                width: 13
                height: 13
                radius: width / 2
                anchors.centerIn: parent
                color: viewSettings.repositioningEnabled ? "#E85A5A" : "white"
            }

            MouseArea {
                anchors.fill: parent
                onClicked: {
                    if (mainWindow.areaInteractionActive)
                        return
                    viewSettings.repositioningEnabled = !viewSettings.repositioningEnabled
                    if (viewSettings.repositioningEnabled)
                        recenterToLastAcceptedPosition()
                }
            }
        }

        Slider {
            id: zoomSlider
            width: 60
            height: Math.min(240, parent.height - y - 24)
            x: repositionButton.x + (repositionButton.width - width) / 2
            y: repositionButton.y + repositionButton.height + 24
            z: 1
            orientation: Qt.Vertical
            from: 11
            to: 19
            value: map.zoomLevel
            onMoved: viewSettings.mapZoomLevel = value

            background: Rectangle {
                x: zoomSlider.leftPadding
                   + (zoomSlider.availableWidth - width) / 2
                y: zoomSlider.topPadding
                width: 12
                height: zoomSlider.availableHeight
                radius: width / 2
                color: "#B33A3A3A"
            }

            handle: Rectangle {
                x: zoomSlider.leftPadding
                   + (zoomSlider.availableWidth - width) / 2
                y: zoomSlider.topPadding
                   + zoomSlider.visualPosition * (zoomSlider.availableHeight - height)
                width: 42
                height: 42
                radius: width / 2
                color: "#CC4A4A4A"
                border.color: "#B32D2D2D"
                border.width: 1
            }
        }
    }

}