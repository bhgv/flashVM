// Copyright (c) 2026 bhgv
// EN: Draw the SVG tools and swatches in the gutters of each vector pane.
// RU: Рисовать инструменты SVG и образцы цвета по краям каждой векторной панели.


// EN: Draw tools at the left of the page and colors or node operations on the
// right. The palette stays inside the pane that owns it, including in an MDI tab.
// RU: Нарисовать инструменты слева, цвета или команды узлов справа. Палитра
// остаётся дочерним клипом своей панели, в том числе во вкладке MDI.
function paintDesktopVectorPalette(pane, width, height, gutter, source, tool) {
    var palette = pane.createEmptyMovieClip("tools", 12);
    var paired = !!pane._desktopVector;
    var commands = [1, 16, 2, 3, 4, 18, 19];
    var strokeLabels = "Brush|Pen|Rectangle|Ellipse|Line|Pick objects|Edit nodes";
    var tools = [1, 5, 2, 3, 4, 6, 7];
    if (paired) {
        commands = [18, 19, 1, 16, 2, 3, 4];
        strokeLabels = "Pick objects|Edit nodes|Brush|Pen|Rectangle|Ellipse|Line";
        tools = [6, 7, 1, 5, 2, 3, 4];
    }
    var added = commands.push(5, 6, 7, 8, 15, 17);
    var labels = strokeLabels + "|Undo|Redo|Thinner|Thicker|Toggle fill|Finish path";
    labels = labels.split("|");
    var wide = Math.max(1, gutter - 6);

    // EN: Attach a button owned by palette. Its depth is the Dis VectorControl
    // command. An empty label makes a swatch. All coordinates are pane-local.
    // RU: Добавить кнопку в palette. Её глубина равна команде Dis VectorControl.
    // Пустая подпись задаёт образец цвета. Координаты относятся к панели.
    var paintCommand = function(command, label, x, y, height, color, selected) {
        var button = palette.createEmptyMovieClip("tool" + command, command);
        button._x = x;
        button._y = y;
        var buttonWidth = wide;
        if (paired * !(x - 3)) {
            buttonWidth = Math.max(1, gutter - 16);
        }
        var edge = 8622754;
        if (selected) {
            edge = 3198719;
        }
        var paint = button.lineStyle(1, edge, 100);
        paint = button.beginFill(color);
        paint = button.moveTo(0, 0);
        paint = button.lineTo(buttonWidth, 0);
        paint = button.lineTo(buttonWidth, height);
        paint = button.lineTo(0, height);
        paint = button.lineTo(0, 0);
        paint = button.endFill();
        if (label) {
            button.svgLabel = label;
            if (paired) {
                var icon = _root.paintDesktopSVGToolIcon(button, command, [0, 0, buttonWidth, height], 2437954);
            } else {
                var text = button.createTextField("label", 1, 0, 0, buttonWidth + 1, height);
                var format = text.getNewTextFormat();
                format.size = Math.max(5, Math.min(9, height - 4));
                format.color = 2107702;
                var styled = text.setNewTextFormat(format);
                text.text = label;
            }
        }
    };

    var step = Math.max(2, Math.min(22, Math.floor((height - 34) / commands.length)));
    var selectedColor = ("0x" + source.substr(8, 8)) * 1;
    var fill = ("0x" + source.substr(24, 8)) * 1;
    var at = 0;
    while (commands.length - at) {
        var selected = !(tool - tools[at]) * Math.max(0, tools.length - at);
        if (!(commands[at] - 15)) {
            selected = fill - 2 * Math.floor(fill / 2);
        }
        var shade = 14739684;
        if (selected) {
            shade = 11457778;
        }
        var painted = paintCommand(commands[at], labels[at], 3, 28 + at * step, Math.max(1, step - 2), shade, selected);
        at = at + 1;
    }
    var colors = [2382532, 14697540, 2267477, 15774499, 2236962, 10040251];
    var nodes = "Add node|Delete node|Break path|Join ends|Make line|Make curve|Cusp|Smooth|Symmetric";
    nodes = nodes.split("|");
    var mode = !(tool - 7) * !paired;
    var named = !(tool - 6) * !!pane._desktopVector.frame[5].length;
    var rows = colors.length + mode * (nodes.length - colors.length);
    step = Math.max(2, Math.min(22, Math.floor((height - 34) / rows)));
    at = 0;
    while (rows - at) {
        var command = 9 + at;
        var caption = "";
        var color = colors[at];
        var active = !(selectedColor - color);
        if (mode) {
            command = 24 + at;
            caption = nodes[at];
            color = 14739684;
            active = false;
        }
        var painted = paintCommand(command, caption, width - gutter + 3, 28 + at * step, Math.max(1, step - 2), color, active);
        at = at + 1;
    }
    if (named) {
        var objectId = paintCommand(33, "Object ID", width - gutter + 3, 28 + rows * step,
            Math.max(1, step - 2), 14739684, false);
    }
    var path = paintCommand(34, "Draw path", width - gutter + 3, 28 + (rows + !!named) * step,
        Math.max(1, step - 2), 14739684, !(tool - 9));
}
