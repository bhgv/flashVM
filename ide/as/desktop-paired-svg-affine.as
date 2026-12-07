// Copyright (c) 2026 bhgv
// EN: Calculate the affine matrix used by live object drags.
// RU: Вычислять аффинную матрицу для предпросмотра перетаскивания фигур.


// EN: Use the press-time edit and the latest snapped page point to map the
// original artwork. The rotation basis comes from the dot and cross products.
// RU: Преобразовать исходный рисунок по состоянию при нажатии и новой
// привязанной точке. Базис поворота вычисляется из скалярного и векторного произведений.
desktopSVGAffine = function(edit, point) {
    var mode = edit[2];
    var start = edit[1];
    var a = 1;
    var b = 0;
    var c = 0;
    var d = 1;
    var x = 0;
    var y = 0;
    if (!(mode - 1)) {
        x = point[0] - start[0];
        y = point[1] - start[1];
    }
    if (!(mode - 2)) {
        var fixed = edit[4];
        if (start[0] - fixed[0]) {
            a = (point[0] - fixed[0]) / (start[0] - fixed[0]);
        }
        if (start[1] - fixed[1]) {
            d = (point[1] - fixed[1]) / (start[1] - fixed[1]);
        }
        x = fixed[0] * (1 - a);
        y = fixed[1] * (1 - d);
    }
    if (!(mode - 3)) {
        var center = edit[3];
        var ux = start[0] - center[0];
        var uy = start[1] - center[1];
        var vx = point[0] - center[0];
        var vy = point[1] - center[1];
        var length = Math.sqrt((ux * ux + uy * uy) * (vx * vx + vy * vy));
        if (length) {
            a = (ux * vx + uy * vy) / length;
            b = (ux * vy - uy * vx) / length;
        }
        c = 0 - b;
        d = a;
        x = center[0] - a * center[0] - c * center[1];
        y = center[1] - b * center[0] - d * center[1];
    }
    return [a, b, c, d, x, y];
};
