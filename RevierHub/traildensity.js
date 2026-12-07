.pragma library

function densityColor(category) {
    var colors = [
        "#C95A5A",
        "#B94A4A",
        "#A83D3D",
        "#963333",
        "#7D2929"
    ]
    return colors[Math.max(0, Math.min(colors.length - 1, category))]
}

function buildLines(cells, maximumDistance, coordinateFactory) {
    if (maximumDistance <= 0 || cells.length < 2)
        return []

    var metersPerDegreeLatitude = 111320.0
    var referenceLatitude = cells[0].latitude * Math.PI / 180.0
    var metersPerDegreeLongitude =
            metersPerDegreeLatitude * Math.max(0.01, Math.cos(referenceLatitude))
    var bucketSize = maximumDistance
    var prepared = []
    var buckets = {}

    for (var index = 0; index < cells.length; ++index) {
        var cell = cells[index]
        var x = cell.longitude * metersPerDegreeLongitude
        var y = cell.latitude * metersPerDegreeLatitude
        var bucketX = Math.floor(x / bucketSize)
        var bucketY = Math.floor(y / bucketSize)
        var key = bucketX + ":" + bucketY
        var preparedCell = {
            index: index,
            cell: cell,
            coordinate: coordinateFactory(cell.latitude, cell.longitude),
            x: x,
            y: y,
            bucketX: bucketX,
            bucketY: bucketY
        }
        prepared.push(preparedCell)
        if (!buckets[key])
            buckets[key] = []
        buckets[key].push(preparedCell)
    }

    var lines = []
    var seen = {}
    for (var originIndex = 0; originIndex < prepared.length; ++originIndex) {
        var origin = prepared[originIndex]
        var neighbors = []

        for (var offsetX = -1; offsetX <= 1; ++offsetX) {
            for (var offsetY = -1; offsetY <= 1; ++offsetY) {
                var bucket = buckets[
                    (origin.bucketX + offsetX) + ":"
                    + (origin.bucketY + offsetY)]
                if (!bucket)
                    continue

                for (var bucketIndex = 0; bucketIndex < bucket.length; ++bucketIndex) {
                    var candidate = bucket[bucketIndex]
                    if (candidate.index === origin.index)
                        continue

                    var deltaX = candidate.x - origin.x
                    var deltaY = candidate.y - origin.y
                    var approximateDistance =
                            Math.sqrt(deltaX * deltaX + deltaY * deltaY)
                    if (approximateDistance <= maximumDistance) {
                        neighbors.push({
                            index: candidate.index,
                            distance: origin.coordinate.distanceTo(
                                candidate.coordinate),
                            coordinate: candidate.coordinate,
                            category: candidate.cell.category
                        })
                    }
                }
            }
        }

        neighbors.sort(function(a, b) {
            return a.distance - b.distance
        })

        for (var neighborIndex = 0;
             neighborIndex < Math.min(2, neighbors.length);
             ++neighborIndex) {
            var next = neighbors[neighborIndex]
            var firstIndex = Math.min(origin.index, next.index)
            var secondIndex = Math.max(origin.index, next.index)
            var edgeKey = firstIndex + ":" + secondIndex
            if (seen[edgeKey])
                continue

            seen[edgeKey] = true
            lines.push({
                path: [origin.coordinate, next.coordinate],
                category: Math.min(origin.cell.category, next.category)
            })
        }
    }

    return lines
}
