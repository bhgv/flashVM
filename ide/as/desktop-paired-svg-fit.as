// Copyright (c) 2026 bhgv
// EN: Fit one brush contour from copied samples in the pane's geometry thread.
// RU: Построить контур кисти из копии точек в потоке геометрии панели.


// EN: Bind the view's copied fit, boundary and output functions on the
// worker. Return a fit for timed samples, nib diameter and page tolerance.
// RU: Подключить копии функций подгонки, сборки границы и записи в потоке.
// Вернуть расчёт для точек с временем, диаметра и допуска в единицах листа.
desktopSVGFit = function(work) {
    var smooth = work[0];
    var straight = work[1];
    var simplify = work[2];
    var clearance = work[3];
    var wall = work[4];
    var caps = work[5];
    var geometry = work[6];
    var arcs = geometry[0];
    var solvers = geometry[1];
    var region = geometry[2];
    var buildEdges = solvers[0];
    var buildCuts = solvers[1];
    var buildLines = solvers[2];
    var buildRegion = region[0];
    var buildSpan = region[1];
    var buildCoverage = region[2];
    var write = geometry[3];
    var join = geometry[4];
    var sweepRegion = geometry[5];
    var buildExposed = geometry[6];
    var grid = geometry[7];
    var edges = buildEdges();
    var cut = buildCuts(edges);
    var lines = buildLines(cut);
    var span = buildSpan(edges[0]);
    var prepare = buildRegion(edges[0], span);
    var coverage = buildCoverage(edges[2]);
    var exposed = buildExposed(edges[1]);
    var ring = write(edges[1]);
    var sweep = sweepRegion([lines[0], lines[1], solvers[3], cut], prepare, coverage, exposed, join, ring, grid);
    var buildPath = arcs[0];
    var place = work[7];
    return function(samples, width, tolerance) {
        var local = place(samples, width);
        var result = false;
        if (local) {
            var points = smooth(local[0]);
            var outline = straight(points, width);
            var direct = false;
            if (!outline * Math.max(0, width - 1)) {
                var reduced = simplify(points);
                if (reduced) {
                    points = reduced;
                    var path = buildPath(reduced, arcs[1], arcs[2], tolerance);
                    if (path[2]) {
                        outline = sweep(path, width);
                        direct = !!outline;
                    }
                    if (!outline) {
                        var fitting = clearance(reduced, width);
                        if (fitting) {
                            var closed = fitting - 1;
                            var forward = wall(reduced, width, 1, closed);
                            var reverse = wall(reduced, width, 0 - 1, closed);
                            if (!!forward * !!reverse) {
                                if (closed) {
                                    outline = forward + reverse;
                                } else {
                                    outline = caps(reduced, width, forward, reverse);
                                }
                            }
                        }
                    }
                    if (!outline * !path[2]) {
                        outline = sweep(path, width);
                        direct = !!outline;
                    }
                }
            }
            result = [points, outline, direct, local[1], local[2]];
        }
        return result;
    };
};
