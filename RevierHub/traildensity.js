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
    var polygons = []
    var metersPerDegreeLatitude = 110540.0

    for (var index = 0; index < cells.length; ++index) {
            var cell = cells[index]
            var cellSize = Number(cell.cellSizeMeters)
            var referenceLatitude = Number(cell.referenceLatitude)
            if (!isFinite(cellSize) || cellSize <= 0
                    || !isFinite(referenceLatitude))
                continue

            var metersPerDegreeLongitude =
                    111320.0 * Math.max(
                        0.01,
                        Math.cos(referenceLatitude * Math.PI / 180.0))
            var west = Number(cell.cellX) * cellSize
                        / metersPerDegreeLongitude
            var east = (Number(cell.cellX) + 1) * cellSize
                       / metersPerDegreeLongitude
            var south = Number(cell.cellY) * cellSize
                        / metersPerDegreeLatitude
            var north = (Number(cell.cellY) + 1) * cellSize
                        / metersPerDegreeLatitude

            polygons.push({
                path: [
                    coordinateFactory(south, west),
                    coordinateFactory(south, east),
                    coordinateFactory(north, east),
                    coordinateFactory(north, west)
                ],
                category: cell.category
            })
    }

    return polygons
}
