// Copyright (c) 2026 bhgv
// EN: Keep the camera and its rubber band local to an SVG pane.
// RU: Хранить камеру и её рамку в локальной SVG-панели.


// EN: Return point zoom and zoom-box operations for the given private model.
// RU: Вернуть масштабирование по точке и рамке для указанной модели.
desktopSVGCamera = function(model) {
    var clamp = function(value, low, high) {
        return Math.max(low, Math.min(high, value));
    };
    var offset = function(delta, old, next) {
        return Math.floor(Math.abs(delta) * old / next) * (1 - 2 * !!Math.max(0, 0 - delta));
    };
    var zoom = function(step, x, y) {
        var camera = model.camera;
        if (step) {
            var old = camera[0];
            var factor = 4 / 5 + 9 / 20 * !(step - 1);
            var next = Math.max(25, Math.min(1600, Math.floor(old * factor)));
            var left = x + offset(camera[1] - x, old, next);
            var top = y + offset(camera[2] - y, old, next);
            model.camera = [next, clamp(left, 0 - 4000, 5000), clamp(top, 0 - 2400, 3000)];
        } else {
            model.camera = [100, 500, 300];
        }
    };
    var frame = function(a, b) {
        var dx = Math.abs(b[0] - a[0]);
        var dy = Math.abs(b[1] - a[1]);
        if (Math.max(0, dx - 3) * Math.max(0, dy - 3)) {
            var zoom = Math.max(25, Math.min(1600, Math.floor(Math.min(100 * model.viewWide / dx, 100 * model.viewHigh / dy))));
            model.camera = [zoom, Math.floor((a[0] + b[0]) / 2), Math.floor((a[1] + b[1]) / 2)];
        }
    };
    return [zoom, frame];
};
