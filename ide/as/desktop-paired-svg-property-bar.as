// Copyright (c) 2026 bhgv
// EN: Present the current SVG selection and construction options above its rulers.
// RU: Показывать выделение SVG и параметры разметки над линейками.


// EN: Create one compact property-bar button, retaining its command and tool name.
// RU: Создать компактную кнопку свойств с командой и названием инструмента.
paintDesktopSVGBarButton = function(bar, command, label, box, active, icon) {
    var button = bar.createEmptyMovieClip("property" + command, command);
    button._x = box[0];
    button.svgLabel = label;
    var width = box[1] - 1;
    button._hitWidth = width;
    button._hitHeight = 17;
    var back = _root.paintDesktopSVGRect(button, 0, 0, width, 17, 14606830 - 2049549 * active);
    if (icon) {
        var mark = _root.paintDesktopSVGToolIcon(button, command, [0, 0, width, 17], 2437954);
    } else {
        var caption = button.createTextField("value", 1, 2, 0, Math.max(1, width - 3), 17);
        var format = caption.getNewTextFormat();
        format.size = 9;
        format.color = 2437954;
        var applied = caption.setNewTextFormat(format);
        caption.text = label;
    }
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
            var measures = width - 4 * cell;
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
                    [measures + at * cell, cell], !!toggles[at], true);
                at = at + 1;
            }
        }
    }
};


// EN: Present the four selection dimensions in ordinary object editing.
// RU: Показать четыре параметра выделения при обычной правке объектов.
paintDesktopSVGMeasureBar = function(bar, measures, fields, picked) {
    var indices = [0, 1, 4, 5];
    var at = 0;
    while (Math.max(0, indices.length - at)) {
        var index = indices[at];
        var field = fields[index];
        var value = field[0] + " —";
        if (picked) {
            value = field[0] + " " + field[1];
        }
        var painted = _root.paintDesktopSVGBarButton(bar, index + 90, value,
            [at * measures / 4, measures / 4], false, false);
        at = at + 1;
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
        var painted = _root.paintDesktopSVGBarButton(bar, 24 + at, labels[at], [at * cell, cell], false, true);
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


// EN: Route style and geometry through their existing window and worker paths.
// RU: Направить ввод формы и оформления в штатные окна и поток документа.
pressDesktopSVGPropertyBar = function(editor, id) {
    if (!(id - 100)) {
        var opened = _root.openDesktopSVGStyle(editor);
    } else {
        var applied = _root.pressDesktopSVGNumericControls(editor, id);
    }
};
