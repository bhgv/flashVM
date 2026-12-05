// Copyright (c) 2026 bhgv
// EN: Present checked SVG fields as a modal property window with visual controls.
// RU: Показывать проверяемые свойства SVG в модальном окне с визуальным вводом.


// EN: Recognize geometry and timing fields with direct numeric adjustment.
// RU: Определить числовые поля геометрии и темпа для изменения кнопками.
desktopSVGPropertyNumeric = function(entry) {
    return !entry.action.indexOf("objectGeometry") + !entry.action.indexOf("movieTiming");
};


// EN: Draw the active property window and the relevant picker or stepper.
// RU: Нарисовать окно свойства и соответствующий выбор либо счётчик.
paintDesktopSVGProperty = function(editor, entry) {
    var pane = editor.pane;
    var width = Math.max(168, Math.min(344, desktopFrontWidth - 20));
    var panel = desktopFront.createEmptyMovieClip("svgProperty", 21);
    panel._x = Math.floor((desktopFrontWidth - width) / 2);
    panel._y = Math.max(8, Math.floor((desktopFrontHeight - 128) / 2));
    var box = _root.paintDesktopSVGRect(panel, 0, 0, width, 128, 14936559);
    var header = _root.paintDesktopSVGRect(panel, 0, 0, width, 26, 12634870);
    var title = panel.createTextField("title", 1, 10, 4, width - 18, 19);
    title.text = entry.title;
    var fieldWidth = width - 20;
    var mode = _root.desktopSVGPropertyNumeric(entry) + !entry.action.indexOf("linkFrame");
    if (mode) {
        fieldWidth = fieldWidth - 78;
        var minus = _root.paintDesktopSVGSceneButton(panel, 70, "−", [10 + fieldWidth, 32, 38, 22], false);
        var plus = _root.paintDesktopSVGSceneButton(panel, 71, "+", [49 + fieldWidth, 32, 38, 22], false);
    }
    var well = _root.paintDesktopSVGRect(panel, 10, 32, fieldWidth, 22, 16777215);
    var value = panel.createTextField("value", 2, 14, 33, fieldWidth - 8, 20);
    var visible = Math.max(8, Math.floor((fieldWidth - 16) / 7));
    value.text = entry.value.substr(Math.max(0, entry.value.length - visible)) + "|";
    if (!entry.action.indexOf("linkFrame") * !!entry.value) {
        var labels = editor.frame[9][10];
        var label = labels[entry.value * 1];
        if (label) {
            value.text = entry.value + " · " + label;
        }
        var current = _root.paintDesktopSVGSceneButton(panel, 74, "Current frame", [10, 61, 93, 21], false);
        var next = _root.paintDesktopSVGSceneButton(panel, 75, "Next label", [105, 61, 82, 21], false);
    }
    if (entry.error) {
        var error = panel.createTextField("error", 3, 10, 81, width - 20, 17);
        error.text = entry.error;
    }
    var cancel = _root.paintDesktopSVGSceneButton(panel, 72, "Cancel", [width - 143, 101, 65, 20], false);
    var apply = _root.paintDesktopSVGSceneButton(panel, 73, "Apply", [width - 75, 101, 65, 20], true);
};


// EN: Step through integer values or walk labelled animation frames.
// RU: Менять целое значение или перебирать кадры с метками.
stepDesktopSVGProperty = function(editor, entry, hit) {
    var frame = !entry.action.indexOf("linkFrame");
    var number = entry.value * 1;
    if (frame) {
        var labels = editor.frame[9][10];
        var high = 120;
        if (!(hit - 74)) {
            number = editor.frame[9][0];
        } else {
            if (!(hit - 75)) {
                var scan = number + 1;
                while (Math.max(0, high - scan + 1) * !labels[scan]) {
                    scan = scan + 1;
                }
                if (Math.max(0, scan - high)) {
                    scan = 1;
                    while (Math.max(0, number - scan + 1) * !labels[scan]) {
                        scan = scan + 1;
                    }
                }
                if (labels[scan]) {
                    number = scan;
                }
            } else {
                number = Math.max(1, Math.min(high, number + 2 * !(hit - 71) - 1));
            }
        }
    } else {
        number = number + 2 * !(hit - 71) - 1;
        if (!entry.action.indexOf("movieTiming")) {
            var minimum = !entry[0];
            var maximum = 120 - 60 * minimum;
            number = Math.max(minimum, Math.min(maximum, number));
        }
    }
    entry.value = "" + number;
    entry.all = false;
    entry.error = "";
    var painted = _root.paintDesktopSVGId(editor);
    var shown = _root.presentDesktopEditor();
};
