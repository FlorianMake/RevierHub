.pragma library

function densityColor(category) {
    var colors = [
            "#3B82F6",
            "#14B8A6",
            "#22C55E",
            "#FACC15",
            "#F97316"
    ]
    return colors[Math.max(0, Math.min(colors.length - 1, category))]
}

function buildPolygons(cells, coordinateFactory) {
    if (cells.length === 0)
            return []

    var metersPerDegreeLatitude = 110540.0
    var rows = {}
    var cellSize = 0
    var referenceLatitude = 0

    for (var index = 0; index < cells.length; ++index) {
            var cell = cells[index]
            var currentCellSize = Number(cell.cellSizeMeters)
            var currentReferenceLatitude = Number(cell.referenceLatitude)
            var cellX = Number(cell.cellX)
            var cellY = Number(cell.cellY)
            if (!isFinite(currentCellSize) || currentCellSize <= 0
                    || !isFinite(currentReferenceLatitude)
                    || !isFinite(cellX) || !isFinite(cellY))
                continue

            if (cellSize === 0) {
                cellSize = currentCellSize
                referenceLatitude = currentReferenceLatitude
            }

            if (!rows[cellY])
                rows[cellY] = {}
            rows[cellY][cellX] = Number(cell.category)
    }

    if (cellSize <= 0)
            return []

    var sortedRows = Object.keys(rows).map(Number).sort(function(a, b) {
            return a - b
    })
    var activeRectangles = {}
    var rectangles = []

    for (var rowIndex = 0; rowIndex < sortedRows.length; ++rowIndex) {
            var rowY = sortedRows[rowIndex]
            var row = rows[rowY]
            var sortedColumns = Object.keys(row).map(Number).sort(function(a, b) {
                return a - b
            })
            if (sortedColumns.length === 0)
                continue

            var runStart = sortedColumns[0]
            var previousColumn = runStart
            var runCategory = row[runStart]

            function finishRun(runEnd) {
                var runKey = runStart + ":" + runEnd + ":" + runCategory
                var rectangle = activeRectangles[runKey]
                if (rectangle && rectangle.y1 === rowY - 1) {
                    rectangle.y1 = rowY
                } else {
                    rectangle = {
                        x0: runStart,
                        x1: runEnd,
                        y0: rowY,
                        y1: rowY,
                        category: runCategory
                    }
                    activeRectangles[runKey] = rectangle
                    rectangles.push(rectangle)
                }
            }

            for (var columnIndex = 1;
                 columnIndex < sortedColumns.length;
                 ++columnIndex) {
                var column = sortedColumns[columnIndex]
                var category = row[column]
                if (column !== previousColumn + 1 || category !== runCategory) {
                    finishRun(previousColumn)
                    runStart = column
                    runCategory = category
                }
                previousColumn = column
            }
            finishRun(previousColumn)
    }

    var metersPerDegreeLongitude =
                111320.0 * Math.max(
                    0.01,
                    Math.cos(referenceLatitude * Math.PI / 180.0))
    var polygons = []
    for (var rectangleIndex = 0;
             rectangleIndex < rectangles.length;
             ++rectangleIndex) {
            var rectangle = rectangles[rectangleIndex]
            var west = rectangle.x0 * cellSize / metersPerDegreeLongitude
            var east = (rectangle.x1 + 1) * cellSize
                       / metersPerDegreeLongitude
            var south = rectangle.y0 * cellSize / metersPerDegreeLatitude
            var north = (rectangle.y1 + 1) * cellSize
                        / metersPerDegreeLatitude
            polygons.push({
                path: [
                    coordinateFactory(south, west),
                    coordinateFactory(south, east),
                    coordinateFactory(north, east),
                    coordinateFactory(north, west)
                ],
                category: rectangle.category
            })
    }

    return polygons
}
