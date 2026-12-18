// Copyright (c) 2026 bhgv
// EN: Rebuild closed contours from oriented Boolean boundaries.
// RU: Восстанавливать замкнутые контуры из направленных рёбер.


// EN: Follow integer boundary vertices with the retained region on the left.
// Reject an incomplete loop and preserve the original document on failure.
// RU: Обойти целые вершины границы, оставляя область слева. Незамкнутый
// результат отклоняется, исходные фигуры сохраняются.
desktopSVGBooleanRings = function(edges, outgoing) {
    var finish = [];
    var start = 0;
    var good = true;
    while (good * Math.max(0, edges.length - start)) {
        var first = edges[start];
        if (!first[2]) {
            var nodes = [[0, first[0][0], first[0][1]]];
            var edge = first;
            var closed = false;
            while (!!edge * !closed) {
                edge[2] = true;
                var a = edge[0];
                var b = edge[1];
                var added = nodes.push([1, b[0], b[1]]);
                closed = !(b[0] - first[0][0]) * !(b[1] - first[0][1]);
                var adjacent = outgoing[b.join(",")];
                var candidate = false;
                var smallest = 7;
                var at = 0;
                while (!closed * Math.max(0, adjacent.length - at)) {
                    var next = adjacent[at];
                    if (!next[2]) {
                        var c = next[1];
                        var turn = Math.atan2(a[1] - b[1], a[0] - b[0]) - Math.atan2(c[1] - b[1], c[0] - b[0]);
                        turn = turn - 2 * Math.PI * Math.floor(turn / (2 * Math.PI));
                        if (Math.max(0, smallest - turn)) {
                            smallest = turn;
                            candidate = next;
                        }
                    }
                    at = at + 1;
                }
                edge = candidate;
            }
            good = closed;
            if (closed * Math.max(0, nodes.length - 3)) {
                nodes[nodes.length - 1] = [4, 0, 0];
                finish = finish.concat(nodes);
            }
        }
        start = start + 1;
    }
    if (!good) {
        finish = false;
    }
    return finish;
};
