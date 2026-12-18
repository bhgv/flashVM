// Copyright (c) 2026 bhgv
// EN: Present bundled SVG diagrams as scalable MovieClip artwork.
// RU: Показывать встроенные схемы SVG как масштабируемый рисунок MovieClip.


// EN: Draw one checked diagram into the supplied page at the calculated scale.
// RU: Нарисовать проверенную схему на странице в рассчитанном масштабе.
drawDesktopTutorialImage = function(page, data, y, scale) {
    var chart = page.createEmptyMovieClip("diagram", 90);
    chart._y = y;
    chart._xscale = scale * 100;
    chart._yscale = scale * 100;
    var replay = [];
    replay.clip = chart;
    var rows = data[2].split("\n");
    var at = 0;
    while (Math.max(0, rows.length - at)) {
        var row = rows[at].split("|");
        if (!row[0].indexOf("path")) {
            var fill = row[1] * 1;
            var stroke = row[2] * 1;
            var pen = chart.lineStyle();
            if (stroke) {
                pen = chart.lineStyle(row[3] * 1, stroke - 1, 100);
            }
            if (fill) {
                var begin = chart.beginFill(fill - 1);
            }
            var copied = _root.replayDesktopSVGPath(replay, row[4]);
            if (fill) {
                var end = chart.endFill();
            }
        } else {
            var size = row[3] * 1;
            var label = chart.createTextField("svgLabel" + at, 1 + at, row[1] * 1, row[2] - size - 2,
                Math.max(12, data[0] - row[1]), size + 8);
            var format = label.getNewTextFormat();
            format.size = size;
            format.color = row[4] - 1;
            var styled = label.setNewTextFormat(format);
            label.text = row[5];
        }
        at = at + 1;
    }
};
