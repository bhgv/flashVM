// Copyright (c) 2026 bhgv
// EN: Build a path by setting anchors and dragging cubic handles.
// RU: Строить путь постановкой узлов и вытягиванием ручек кубических кривых.


// EN: Own the unfinished anchors and return a reducer for ordered pointer data.
// RU: Хранить незавершённые опоры и вернуть обработчик событий указателя.
desktopSVGPathPen = function(model, insert) {
    var anchors = [];
    var start = false;
    var close = false;


    // EN: Convert temporary [anchor, outgoing handle] pairs into a path.
    // RU: Преобразовать временные пары из опоры и исходящей ручки в путь.
    var shape = function(points, closed) {
        var first = points[0];
        var nodes = [[0, first[0], first[1]]];
        var at = 1;
        var end = points.length + !!closed;
        while (Math.max(0, end - at)) {
            var before = points[at - 1];
            var next = points[at];
            if (!(at - points.length)) {
                next = first;
            }
            var node = [1, next[0], next[1]];
            if (Math.abs(before[2] - before[0]) + Math.abs(before[3] - before[1]) +
                Math.abs(next[2] - next[0]) + Math.abs(next[3] - next[1])) {
                var x = Math.max(0 - 4000, Math.min(5000, 2 * next[0] - next[2]));
                var y = Math.max(0 - 2400, Math.min(3000, 2 * next[1] - next[3]));
                node = [3, next[0], next[1], before[2], before[3], x, y];
            }
            var added = nodes.push(node);
            at = at + 1;
        }
        if (closed) {
            var added = nodes.push([4, 0, 0]);
        }
        return [model.color, model.width, model.fill * !!closed, nodes, "", 0];
    };


    // EN/RU: Discard the uncommitted path / Отбросить незавершённый путь.
    model.cancelPath = function() {
        anchors = [];
        start = false;
        close = false;
        model.penDraft = false;
    };


    // EN/RU: Finish one open path / Завершить один открытый путь.
    model.finishPath = function() {
        if (Math.max(0, anchors.length - 1)) {
            var added = insert(shape(anchors, false));
        }
        model.cancelPath();
    };


    // EN: Use the pressed point as an anchor; the released point sets its arm.
    // RU: Использовать начало жеста как опору, а отпускание как её ручку.
    return function(phase, point, radius) {
        if (!(phase - 1)) {
            start = point;
            var first = anchors[0];
            close = Math.max(0, anchors.length - 2) *
                !Math.max(0, Math.abs(point[0] - first[0]) + Math.abs(point[1] - first[1]) - radius);
        }
        if (!!start * !Math.max(0, anchors.length - 4093)) {
            var points = anchors.slice();
            if (!close) {
                var appended = points.push([start[0], start[1], point[0], point[1]]);
            }
            if (Math.max(0, points.length - 1)) {
                model.penDraft = shape(points, close);
                model.penDraft.outline = true;
            }
            model.movingNode = [start[0], start[1], point[0], point[1]];
            if (!(phase - 3)) {
                if (close) {
                    var added = insert(model.penDraft);
                    model.cancelPath();
                } else {
                    anchors = points;
                    start = false;
                }
            }
        }
    };
};
