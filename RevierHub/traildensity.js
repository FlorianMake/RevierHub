.pragma library

function densityColor(category) {
    var sessionCount = Number(category)
    if (!isFinite(sessionCount) || sessionCount <= 6)
        return "#6EE7B7"
    if (sessionCount <= 9)
        return "#FACC15"
    return "#F97316"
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

function expandPath(vertices, scale) {
    if (scale <= 1 || vertices.length < 3)
        return vertices

    var centerX = 0
    var centerY = 0
    for (var index = 0; index < vertices.length; ++index) {
        centerX += vertices[index].x
        centerY += vertices[index].y
    }
    centerX /= vertices.length
    centerY /= vertices.length

    var expanded = []
    for (var vertexIndex = 0; vertexIndex < vertices.length; ++vertexIndex) {
        var vertex = vertices[vertexIndex]
        expanded.push({
            x: centerX + (vertex.x - centerX) * scale,
            y: centerY + (vertex.y - centerY) * scale
        })
    }
    return expanded
}

function boundaryPolygons(edges, sessionCount, visualScale, cellSize,
                          referenceLatitude,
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
            simplified = expandPath(simplified, visualScale)
            if (simplified.length < 3)
                continue

            var path = []
            for (var vertexIndex = 0;
                 vertexIndex < simplified.length;
                 ++vertexIndex) {
                path.push(coordinateFor(simplified[vertexIndex]))
            }
            polygons.push({ path: path, category: sessionCount })
    }

    return polygons
}

function buildPolygons(cells, coordinateFactory) {
    if (cells.length === 0)
            return []

    var cellSize = 0
    var referenceLatitude = 0
    var cellMap = {}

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
            var sessionCount = Number(cell.sessionCount)
            if (!isFinite(sessionCount) || sessionCount < 0)
                sessionCount = 0
            cellMap[vertexKey(cellX, cellY)] = {
                x: cellX,
                y: cellY,
                category: category,
                sessionCount: sessionCount
            }
    }

    if (cellSize <= 0)
            return []

    var polygons = []
    var visited = {}
    var cellKeys = Object.keys(cellMap)
    for (var cellIndex = 0; cellIndex < cellKeys.length; ++cellIndex) {
            var firstKey = cellKeys[cellIndex]
            if (visited[firstKey])
                continue

            var component = []
            var queue = [cellMap[firstKey]]
            visited[firstKey] = true
            var sessionCounts = []
            var queueIndex = 0

            while (queueIndex < queue.length) {
                var current = queue[queueIndex++]
                component.push(current)
                sessionCounts.push(current.sessionCount)

                var neighbors = [
                    [current.x - 1, current.y],
                    [current.x + 1, current.y],
                    [current.x, current.y - 1],
                    [current.x, current.y + 1]
                ]
                for (var neighborIndex = 0;
                     neighborIndex < neighbors.length;
                     ++neighborIndex) {
                    var neighborKey = vertexKey(
                        neighbors[neighborIndex][0],
                        neighbors[neighborIndex][1])
                    if (cellMap[neighborKey] && !visited[neighborKey]) {
                        visited[neighborKey] = true
                        queue.push(cellMap[neighborKey])
                    }
                }
            }

            sessionCounts.sort(function(left, right) {
                return left - right
            })
            var percentileIndex = Math.floor((sessionCounts.length - 1) * 0.75)
            var densityValue = sessionCounts[percentileIndex]
            var visualScale = 1.05
                + Math.min(1.0, densityValue / 10.0) * 0.05
            var edges = {}
            for (var componentIndex = 0;
                 componentIndex < component.length;
                 ++componentIndex) {
                var cell = component[componentIndex]
                addBoundaryEdge(edges, cell.x, cell.y, cell.x + 1, cell.y)
                addBoundaryEdge(
                    edges, cell.x + 1, cell.y, cell.x + 1, cell.y + 1)
                addBoundaryEdge(
                    edges, cell.x + 1, cell.y + 1, cell.x, cell.y + 1)
                addBoundaryEdge(edges, cell.x, cell.y + 1, cell.x, cell.y)
            }

            polygons = polygons.concat(
                boundaryPolygons(
                    edges,
                    densityValue,
                    visualScale,
                    cellSize,
                    referenceLatitude,
                    coordinateFactory))
    }

    return polygons
}
