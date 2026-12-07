// Copyright (c) 2026 bhgv
// EN: Present the current SVG selection and construction options above its rulers.
// RU: Показывать выделение SVG и параметры разметки над линейками.


// EN: Draw the toolbar command and retain its tooltip label. Box holds x, width and optional y.
// RU: Нарисовать кнопку панели и запомнить подсказку. В box лежат x, ширина и необязательный y.
paintDesktopSVGBarButton = function(bar, command, label, box, active) {
    var button = bar.createEmptyMovieClip("property" + command, command);
    button._x = box[0];
    if (box[2]) {
        button._y = box[2];
    }
    button.svgLabel = label;
    var width = box[1] - 1;
    button._hitWidth = width;
    button._hitHeight = 17;
    var back = _root.paintDesktopSVGRect(button, 0, 0, width, 17, 14606830 - 2049549 * active);
    var mark = _root.paintDesktopSVGToolIcon(button, command, [0, 0, width, 17], 2437954);
};


// EN: Redraw only when geometry, active options or the pane width changes.
// RU: Перерисовать панель только при смене геометрии, настроек или ширины окна.
paintDesktopSVGPropertyBar = function(editor) {
    var pane = editor.pane;
    if (!!pane * !!editor.frame) {
        var old = pane.getInstanceAtDepth(14);
        var rulers = _root.desktopSVGRulerState(editor);
        var fields = _root.desktopSVGNumericFields(editor);
        var picked = !!editor.frame[5].length * !rulers.originPending;
        var node = !(editor.frame[3][0] - 7);
        var key = pane._hitWidth + "|" + node + "|" + fields.join("|") + "|" + picked + "|" + rulers.snapGuides +
            "|" + rulers.snapNodes + "|" + rulers.setOrigin;
        var previous = "";
        if (old) {
            previous = old.key;
        }
        if (!!key.indexOf(previous) + Math.abs(key.length - previous.length)) {
            var bar = pane.createEmptyMovieClip("properties", 14);
            bar._x = editor.gutter + 3;
            bar._y = 24;
            bar.key = key;
            var width = pane._hitWidth - 2 * editor.gutter - 6;
            var cell = Math.min(22, Math.floor(width / 8));
            var measures = width - 4 * cell * !editor.propertyWrap;
            if (node) {
                var nodes = _root.paintDesktopSVGNodeBar(bar, measures);
            } else {
                var numbers = _root.paintDesktopSVGMeasureBar(bar, measures, fields, picked);
            }
            var commands = [96, 97, 98, 100];
            var labels = ["Snap to guides", "Snap to contour nodes", "Set zero", "Object style"];
            var toggles = [rulers.snapGuides, rulers.snapNodes, rulers.setOrigin, false];
            var at = 0;
            while (Math.max(0, commands.length - at)) {
                var painted = _root.paintDesktopSVGBarButton(bar, commands[at], labels[at],
                    [measures * !editor.propertyWrap + at * cell, cell, 19 * editor.propertyWrap], !!toggles[at]);
                at = at + 1;
            }
        }
    }
};


// EN: Present node operations in the contextual bar while keeping colors visible.
// RU: Показать команды узлов в контекстной панели, оставляя цвета видимыми.
paintDesktopSVGNodeBar = function(bar, width) {
    var labelText = "Add node|Delete node|Break path|Join ends|Make line|Make curve|Cusp|Smooth|Symmetric";
    var labels = labelText.split("|");
    var cell = width / labels.length;
    var at = 0;
    while (Math.max(0, labels.length - at)) {
        var painted = _root.paintDesktopSVGBarButton(bar, 24 + at, labels[at], [at * cell, cell], false);
        at = at + 1;
    }
};


// EN: Return the command at a stage position in the pane-local property bar.
// RU: Вернуть команду панели свойств по координатам сцены.
desktopSVGPropertyBarHit = function(editor, x, y) {
    var bar = editor.pane.getInstanceAtDepth(14);
    var id = 0;
    if (bar) {
        id = bar.getChildDepthAtPoint(x, y);
    }
    return id;
};


// EN: Activate a property command at the supplied stage point; geometry stays in the bar.
// RU: Включить свойство в указанной точке сцены. Геометрию менять в самой панели.
pressDesktopSVGPropertyBar = function(editor, id, x, y) {
    if (!(id - 100)) {
        var opened = _root.openDesktopSVGStyle(editor);
    } else {
        if (Math.max(0, id - 95)) {
            var applied = _root.pressDesktopSVGNumericControls(editor, id);
        } else {
            var edited = _root.pressDesktopSVGMeasure(editor, id, x, y);
        }
    }
};
