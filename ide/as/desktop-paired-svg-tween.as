// Copyright (c) 2026 bhgv
// EN: Sample the placement of named instances between two authored keys.
// RU: Вычислять размещение именованных экземпляров между ключевыми кадрами.


// EN: Install a read-only sampler on the document worker. A span belongs to
// its left key and matches only placements of the same symbol with the same ID.
// RU: Подключить чтение промежуточного кадра. Интервал принадлежит левому ключу
// и связывает экземпляры одного символа с одинаковым ID.
desktopSVGTween = function(model, shapeTween, fallback) {
    // EN: Decompose a placement quad into center, rotation, scale and shear.
    // RU: Разложить рамку экземпляра на центр, угол, масштаб и скос.
    var pose = function(nodes) {
        var x = nodes[0][1];
        var y = nodes[0][2];
        var ux = nodes[1][1] - x;
        var uy = nodes[1][2] - y;
        var vx = nodes[3][1] - x;
        var vy = nodes[3][2] - y;
        var angle = Math.atan2(uy, ux);
        var co = Math.cos(angle);
        var si = Math.sin(angle);
        return [x + (ux + vx) / 2, y + (uy + vy) / 2, angle,
            Math.sqrt(ux * ux + uy * uy), vx * co + vy * si, vy * co - vx * si];
    };

    // EN: Round one sampled point into the same units as authored positions.
    // RU: Округлить промежуточную точку до единиц редактируемых координат.
    var corner = function(verb, x, y) {
        return [verb, Math.max(0 - 4000, Math.min(5000, Math.round(x))),
            Math.max(0 - 2400, Math.min(3000, Math.round(y)))];
    };

    // EN: Sample the placement using the left key's local registration in the shared library.
    // RU: Интерполировать размещение с локальной точкой регистрации левого ключа.
    var interpolate = function(left, right, t, library) {
        var a = pose(left[3]);
        var b = pose(right[3]);
        var delta = b[2] - a[2];
        var angle = a[2] + t * Math.atan2(Math.sin(delta), Math.cos(delta));
        var co = Math.cos(angle);
        var si = Math.sin(angle);
        var sx = a[3] + t * (b[3] - a[3]);
        var skew = a[4] + t * (b[4] - a[4]);
        var sy = a[5] + t * (b[5] - a[5]);
        var ux = sx * co;
        var uy = sx * si;
        var vx = skew * co - sy * si;
        var vy = skew * si + sy * co;
        var x = a[0] + t * (b[0] - a[0]) - (ux + vx) / 2;
        var y = a[1] + t * (b[1] - a[1]) - (uy + vy) / 2;
        var shape = left.slice();
        shape[3] = [corner(0, x, y), corner(1, x + ux, y + uy),
            corner(1, x + ux + vx, y + uy + vy), corner(1, x + vx, y + vy), [4, 0, 0]];
        shape[5] = 0;
        if (left[11]) {
            model.sampleRegistration(shape, left, library);
        }
        return shape;
    };

    // EN/RU: Keep the two interpolation bits / Сохранить два флага интерполяции.
    model.tweenFlags = function(key) {
        var flags = model.keyFlags(key);
        var stopped = Math.floor(flags / 2);
        return flags - 2 * (stopped - 2 * Math.floor(stopped / 2));
    };

    // EN: Tell edits whether frame falls strictly inside an interpolation span.
    // RU: Определить, попадает ли кадр внутрь интервала интерполяции.
    model.insideTween = function(keys, index, frame) {
        return model.tweenFlags(keys[index]) * Math.max(0, frame - keys[index][0]) *
            Math.max(0, keys.length - index - 1);
    };

    // EN: Sample the requested frame of a track with its document's shared library.
    // RU: Вычислить рисунок кадра дорожки с общей библиотекой документа.
    model.sample = function(track, frame, library) {
        var keys = track[2];
        var index = model.exposure(track, frame);
        var left = keys[index];
        var result = left[1];
        if (model.insideTween(keys, index, frame)) {
            var right = keys[index + 1];
            var t = (frame - left[0]) / (right[0] - left[0]);
            var flags = model.tweenFlags(left);
            var geometric = Math.floor(flags / 4);
            var placement = flags - 4 * geometric;
            var byId = [];
            var at = 0;
            while (Math.max(0, right[1].length - at)) {
                var match = right[1][at];
                if (match[6]) {
                    byId["id_" + match[6]] = match;
                }
                at = at + 1;
            }
            result = left[1].slice();
            at = 0;
            while (Math.max(0, result.length - at)) {
                var shape = result[at];
                var target = byId["id_" + shape[6]];
                if (!shape[6] * geometric * !(result.length - right[1].length) * !right[1][at][6]) {
                    target = right[1][at];
                }
                if (!!target * placement * !!shape[7] * !(shape[7] - target[7])) {
                    result[at] = interpolate(shape, target, t, library);
                }
                if (!!target * geometric * !shape[7] * !target[7]) {
                    result[at] = shapeTween(shape, target, t, fallback);
                }
                at = at + 1;
            }
        }
        return result;
    };

    // EN: Return paths on the visible layers at frame, in paint order.
    // RU: Вернуть пути видимых слоёв в данном кадре по порядку отрисовки.
    model.scenePaths = function(scene, frame) {
        var shapes = [];
        var layers = scene[0];
        var index = 0;
        while (Math.max(0, layers.length - index)) {
            var layer = layers[index];
            if (layer[1]) {
                var part = model.sample(layer, frame, scene[1]);
                shapes = shapes.concat(part);
            }
            index = index + 1;
        }
        return shapes;
    };

    // EN: Keep one immutable set of display identities for fragment reads.
    // RU: Удержать неизменные ID отображения для чтения частей рисунка.
    model.visiblePaths = function() {
        var shapes = model.shapes;
        if (model.scene) {
            if (!model.projected) {
                model.projected = [];
                var scene = model.sceneValue();
                var layers = scene[0];
                var at = 0;
                while (Math.max(0, layers.length - at)) {
                    var layer = layers[at];
                    if (layer[1]) {
                        var part = model.shapes;
                        if (at - model.layer) {
                            part = model.sample(layer, model.frame, scene[1]);
                        }
                        var tagged = model.identify(part);
                        model.projected = model.projected.concat(part);
                    }
                    at = at + 1;
                }
            }
            shapes = model.projected;
        }
        return shapes;
    };
};
