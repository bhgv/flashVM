// Copyright (c) 2026 bhgv
// EN: Fit one brush contour from copied samples in the pane's geometry thread.
// RU: Построить контур кисти из копии точек в потоке геометрии панели.


// EN: Compose the straight and curved nib primitives supplied by the view.
// RU: Собрать прямые и кривые контуры из переданных функций кисти.
desktopSVGFit = function(work) {
    var smooth = work[0];
    var straight = work[1];
    var simplify = work[2];
    var clearance = work[3];
    var wall = work[4];
    var caps = work[5];
    return function(samples, width) {
        var points = smooth(samples);
        var outline = straight(points, width);
        if (!outline * Math.max(0, width - 1)) {
            var reduced = simplify(points);
            if (reduced) {
                points = reduced;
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
        }
        return [points, outline];
    };
};
