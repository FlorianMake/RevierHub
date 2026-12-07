.pragma library

function densityColor(category) {
    var colors = [
            "#3B82F6",
            "#14B8A6",
            "#22C55E",
            "#FACC15",
            "#F97316"
    ]
    var numericCategory = Number(category)
    if (!isFinite(numericCategory))
        numericCategory = 0
    var value = Math.max(0, Math.min(colors.length - 1, numericCategory))
    var lowerIndex = Math.floor(value)
    var upperIndex = Math.ceil(value)
    if (lowerIndex === upperIndex)
        return colors[lowerIndex]

    function channel(color, offset) {
        return parseInt(color.substr(offset, 2), 16)
    }

    var fraction = value - lowerIndex
    var red = Math.round(
        channel(colors[lowerIndex], 1)
        + (channel(colors[upperIndex], 1)
           - channel(colors[lowerIndex], 1)) * fraction)
    var green = Math.round(
        channel(colors[lowerIndex], 3)
        + (channel(colors[upperIndex], 3)
           - channel(colors[lowerIndex], 3)) * fraction)
    var blue = Math.round(
        channel(colors[lowerIndex], 5)
        + (channel(colors[upperIndex], 5)
           - channel(colors[lowerIndex], 5)) * fraction)

    function hex(value) {
        var result = value.toString(16)
        return result.length === 1 ? "0" + result : result
    }

    return "#" + hex(red) + hex(green) + hex(blue)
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
            cellMap[vertexKey(cellX, cellY)] = {
                x: cellX,
                y: cellY,
                category: category,
                weight: Math.max(1, Number(cell.sessionCount) || 0)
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
            var weightedCategory = 0
            var totalWeight = 0
            var queueIndex = 0

            while (queueIndex < queue.length) {
                var current = queue[queueIndex++]
                component.push(current)
                weightedCategory += current.category * current.weight
                totalWeight += current.weight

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
                    weightedCategory / totalWeight,
                    cellSize,
                    referenceLatitude,
                    coordinateFactory))
    }

    return polygons
}
