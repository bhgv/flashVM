// Copyright (c) 2026 bhgv
// EN: Draw the visual fill, stroke and gradient controls for an appearance draft.
// RU: Рисовать визуальные элементы заливки, обводки и градиента черновика.


// EN: Paint one labelled slider track. The shared geometry also serves input.
// RU: Нарисовать подписанный ползунок. Те же размеры используются при вводе.
paintDesktopSVGStyleSlider = function(panel, index, label, value, low, high, width, tint) {
    var y = 55 + index * 19;
    var title = panel.createTextField("slider" + index, 40 + index, 8, y - 3, 82, 18);
    title.text = label + " " + value;
    var rail = _root.paintDesktopSVGRect(panel, 92, y + 3, width - 104, 7, 6581617);
    var active = (width - 104) * (value - low) / (high - low);
    var fill = _root.paintDesktopSVGRect(panel, 92, y + 3, Math.max(1, active), 7, tint);
    var knob = _root.paintDesktopSVGRect(panel, 89 + active, y, 6, 13, 16777215);
};


// EN: Paint swatches, six independent sliders and the two transaction buttons.
// RU: Нарисовать образцы, шесть ползунков и две кнопки завершения правки.
paintDesktopSVGStyle = function(editor) {
    var pane = editor.pane;
    var draft = editor.styleEdit;
    var panel = pane.createEmptyMovieClip("appearance", 18);
    var width = Math.max(176, Math.min(328, pane._hitWidth - 16));
    var topLeft = [];
    topLeft.x = (pane._hitWidth - width) / 2;
    topLeft.y = 23;
    var far = [];
    far.x = topLeft.x + width;
    far.y = topLeft.y + 222;
    var mapped = pane.localToGlobal(topLeft);
    var mapped = pane.localToGlobal(far);
    topLeft.x = Math.max(4, topLeft.x - Math.max(0, far.x - desktopFrontWidth + 4));
    topLeft.y = Math.max(4, topLeft.y - Math.max(0, far.y - desktopFrontHeight + 4));
    var local = pane.globalToLocal(topLeft);
    panel._x = topLeft.x;
    panel._y = topLeft.y;
    panel.styleWidth = width;
    var border = _root.paintDesktopSVGRect(panel, 0, 0, width, 222, 3751758);
    var body = _root.paintDesktopSVGRect(panel, 1, 1, width - 2, 220, 15132390);
    var header = _root.paintDesktopSVGRect(panel, 1, 1, width - 2, 23, 10531503);
    var title = panel.createTextField("title", 30, 8, 3, width - 16, 20);
    title.text = "Object style";
    var choices = [0, 1, 5];
    var names = ["Fill", "Stroke", "Gradient"];
    var cell = (width - 12) / 4;
    var row = 0;
    while (Math.max(0, choices.length - row)) {
        var x = 6 + row * cell;
        var key = choices[row];
        var button = _root.paintDesktopSVGSceneButton(panel, 70 + row, names[row],
            [x, 29, cell, 19], !(key - draft.paint));
        var color = draft.fields[key];
        if (color + 1) {
            var swatch = _root.paintDesktopSVGRect(button, cell - 13, 5, 8, 8, color);
        }
        row = row + 1;
    }
    var noPaint = _root.paintDesktopSVGSceneButton(panel, 73, "None", [6 + 3 * cell, 29, cell, 19], false);
    var color = Math.max(0, draft.fields[draft.paint]);
    var red = _root.paintDesktopSVGStyleSlider(panel, 0, "Red", Math.floor(color / 65536), 0, 255, width, 14828610);
    var green = _root.paintDesktopSVGStyleSlider(panel, 1, "Green", Math.floor(color / 256) - 256 * Math.floor(color / 65536), 0, 255, width, 5744995);
    var blue = _root.paintDesktopSVGStyleSlider(panel, 2, "Blue", color - 256 * Math.floor(color / 256), 0, 255, width, 4887784);
    var weight = _root.paintDesktopSVGStyleSlider(panel, 3, "Width", draft.fields[2], 1, 32, width, 5335959);
    var fillAlpha = _root.paintDesktopSVGStyleSlider(panel, 4, "Fill %", draft.fields[3], 0, 100, width, 5335959);
    var strokeAlpha = _root.paintDesktopSVGStyleSlider(panel, 5, "Stroke %", draft.fields[4], 0, 100, width, 5335959);
    var notice = panel.createTextField("notice", 34, 8, 169, width - 16, 22);
    notice.text = draft.error;
    var apply = _root.paintDesktopSVGSceneButton(panel, 74, "Apply", [width - 140, 194, 66, 20], true);
    var cancel = _root.paintDesktopSVGSceneButton(panel, 75, "Cancel", [width - 72, 194, 66, 20], false);
    var shown = _root.presentDesktopEditor(pane);
};
