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

function vertexKey(x, y) {
    return x + ":" + y
}

function edgeKey(x0, y0, x1, y1) {
    return vertexKey(x0, y0) + ">" + vertexKey(x1, y1)
}

function addBoundaryEdge(edges, x0, y0, x1, y1) {
    var key = edgeKey(x0, y0, x1, y1)
    var reverseKey = edgeKey(x1, y1, x0, y0)
    if (edges[reverseKey])
            delete edges[reverseKey]
    else
            edges[key] = { x0: x0, y0: y0, x1: x1, y1: y1 }
}

function simplifyPath(vertices) {
    if (vertices.length < 3)
            return vertices

    var simplified = []
    for (var index = 0; index < vertices.length; ++index) {
            var previous = vertices[
                (index + vertices.length - 1) % vertices.length]
            var current = vertices[index]
            var next = vertices[(index + 1) % vertices.length]
            var cross =
                    (current.x - previous.x) * (next.y - current.y)
                    - (current.y - previous.y) * (next.x - current.x)
            if (cross !== 0)
                simplified.push(current)
    }
    return simplified
}

function smoothPath(vertices, iterations) {
    var smoothed = vertices
    for (var iteration = 0; iteration < iterations; ++iteration) {
        if (smoothed.length < 3)
            break

        var nextPath = []
        for (var index = 0; index < smoothed.length; ++index) {
            var current = smoothed[index]
            var next = smoothed[(index + 1) % smoothed.length]
            nextPath.push({
                x: current.x * 0.75 + next.x * 0.25,
                y: current.y * 0.75 + next.y * 0.25
            })
            nextPath.push({
                x: current.x * 0.25 + next.x * 0.75,
                y: current.y * 0.25 + next.y * 0.75
            })
        }
        smoothed = nextPath
    }
    return smoothed
}

function boundaryPolygons(edges, category, cellSize, referenceLatitude,
                              coordinateFactory) {
    var outgoing = {}
    var edgeKeys = Object.keys(edges)
    for (var index = 0; index < edgeKeys.length; ++index) {
            var key = edgeKeys[index]
            var edge = edges[key]
            var startKey = vertexKey(edge.x0, edge.y0)
            if (!outgoing[startKey])
                outgoing[startKey] = []
            outgoing[startKey].push(key)
    }

    var used = {}
    var polygons = []
    var metersPerDegreeLatitude = 110540.0
    var metersPerDegreeLongitude =
                111320.0 * Math.max(
                    0.01,
                    Math.cos(referenceLatitude * Math.PI / 180.0))

    function coordinateFor(vertex) {
            return coordinateFactory(
                vertex.y * cellSize / metersPerDegreeLatitude,
                vertex.x * cellSize / metersPerDegreeLongitude)
    }

    for (var edgeIndex = 0; edgeIndex < edgeKeys.length; ++edgeIndex) {
            var firstKey = edgeKeys[edgeIndex]
            if (used[firstKey])
                continue

            var firstEdge = edges[firstKey]
            var startKey = vertexKey(firstEdge.x0, firstEdge.y0)
            var currentKey = firstKey
            var vertices = []
            var closed = false

            while (currentKey && !used[currentKey]) {
                var current = edges[currentKey]
                used[currentKey] = true
                vertices.push({ x: current.x0, y: current.y0 })

                var endKey = vertexKey(current.x1, current.y1)
                if (endKey === startKey) {
                    closed = true
                    break
                }

                var nextEdges = outgoing[endKey] || []
                currentKey = null
                for (var nextIndex = 0; nextIndex < nextEdges.length; ++nextIndex) {
                    if (!used[nextEdges[nextIndex]]) {
                        currentKey = nextEdges[nextIndex]
                        break
                    }
                }
            }

            if (!closed)
                continue

            var simplified = smoothPath(simplifyPath(vertices), 2)
            if (simplified.length < 3)
                continue

            var path = []
            for (var vertexIndex = 0;
                 vertexIndex < simplified.length;
                 ++vertexIndex) {
                path.push(coordinateFor(simplified[vertexIndex]))
            }
            polygons.push({ path: path, category: category })
    }

    return polygons
}

function buildPolygons(cells, coordinateFactory) {
    if (cells.length === 0)
            return []

    var cellSize = 0
    var referenceLatitude = 0
    var edgesByCategory = {}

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

            var category = Number(cell.category)
            if (!isFinite(category))
                continue
            if (!edgesByCategory[category])
                edgesByCategory[category] = {}

            var edges = edgesByCategory[category]
            addBoundaryEdge(edges, cellX, cellY, cellX + 1, cellY)
            addBoundaryEdge(edges, cellX + 1, cellY, cellX + 1, cellY + 1)
            addBoundaryEdge(edges, cellX + 1, cellY + 1, cellX, cellY + 1)
            addBoundaryEdge(edges, cellX, cellY + 1, cellX, cellY)
    }

    if (cellSize <= 0)
            return []

    var rectangles = []
    var categories = Object.keys(edgesByCategory)
    for (var categoryIndex = 0;
             categoryIndex < categories.length;
             ++categoryIndex) {
            var category = Number(categories[categoryIndex])
            rectangles = rectangles.concat(
                boundaryPolygons(
                    edgesByCategory[categories[categoryIndex]],
                    category,
                    cellSize,
                    referenceLatitude,
                    coordinateFactory))
    }

    return rectangles
}
