// Copyright (c) 2026 bhgv
// EN: Inspect and navigate the copied Watch graph created by the real paused movie.
// RU: Проверять и обходить копию графа Watch от остановленного ролика.


// EN: Find the exact named field in a copied frame or object.
// RU: Найти поле по точному имени в копии кадра или объекта.
pairedMovieDebugField = function(watch, parent, name) {
    var fields = watch.parents[parent];
    var result = false;
    var at = 0;
    while (!result * Math.max(0, fields.length - at)) {
        var field = fields[at];
        if (!field[3].indexOf(name) * !(field[3].length - name.length)) {
            result = field;
        }
        at = at + 1;
    }
    return result;
};


// EN: Follow an actual graph node in the pane and keep the chosen local for source navigation.
// RU: Перейти по узлу графа в окне и выбрать локальную переменную для перехода в исходник.
pairedMovieDebugGraph = function(watch) {
    var payload = _root.pairedMovieDebugField(watch, watch.sceneTarget, "payload");
    var alias = _root.pairedMovieDebugField(watch, watch.sceneTarget, "alias");
    var cycle = _root.pairedMovieDebugField(watch, payload[1], "self");
    var local = _root.pairedMovieDebugField(watch, "f0", "total");
    var ready = !!payload * !alias[1].indexOf(payload[1]) * !cycle[1].indexOf(payload[1]) *
        !(watch.incoming[payload[1]].length - 3) * !(local[4] * 1 - 7);
    if (ready) {
        var pane = watch.window.pane;
        watch.mode = 1;
        watch.focus = payload[1];
        var drawn = _root.paintDesktopWatchPane(watch, pane, pane.details, []);
        var down = [];
        down.x = 10;
        down.y = 24;
        var converted = pane.watch.graph.nodes.localToGlobal(down);
        var clicked = _root.desktopWatchClick(watch, pane, down.x, down.y);
        ready = !watch.focus.indexOf(watch.sceneTarget) * !(watch.focus.length - watch.sceneTarget.length);
        watch.mode = 0;
        watch.symbol = local[6];
        watch.sceneSymbol = false;
        var drawn = _root.paintDesktopWatchPane(watch, pane, pane.details, []);
    }
    return ready;
};


// EN: Find a gutter pixel from the actual shaped TextField, then click the visible row.
// RU: Найти пиксель по фактической раскладке TextField и нажать на показанную строку.
pairedMovieGutter = function(draft, line) {
    var gutter = draft.pane.lineNumbers;
    var point = [];
    var y = 2;
    var placed = false;
    while (!placed && y < gutter._height) {
        point.x = gutter._x + gutter._width - 3;
        point.y = gutter._y + y;
        var converted = draft.pane.localToGlobal(point);
        var at = draft.pane.getTextScalarAtPoint(3, point.x, point.y);
        var row = gutter.text.substr(0, at).split("\n").length - 1;
        if (at >= 0 && gutter.text.split("\n")[row] * 1 == line) {
            placed = _root.routeDesktopDebugSourcePress(draft, 2, 1, 2, point.x, point.y);
        }
        y = y + 3;
    }
    return placed;
};


// EN: Press the real button using the preview's current global coordinates.
// RU: Нажать настоящую кнопку в глобальных координатах предпросмотра.
pairedMovieToolbar = function(editor, action) {
    var pane = editor.movieWindow.pane;
    var button = pane.getInstanceAtDepth(action);
    if (button) {
        var point = [];
        point.x = 5;
        point.y = 5;
        var converted = button.localToGlobal(point);
        var hit = _root.desktopMovieToolbarHit(editor.movieWindow, point.x, point.y);
        var pressed = _root.handleDesktopMovieNoteCommand(editor.movieWindow, hit);
    }
};


// EN: Find the shaped text hit for an exact UTF-16 position in the visible view.
// RU: Найти координаты в раскладке для точной позиции UTF-16 видимого текста.
pairedMovieWordPoint = function(draft, offset) {
    var body = draft.pane.body;
    var text = draft.frame[2];
    var local = offset - draft.frame[5][0];
    var line = text.substr(0, local).split("\n").length - 1;
    var point = [];
    var found = false;
    var y = 3;
    while (!found * Math.max(0, body._height - y)) {
        point.x = body._x + 2;
        point.y = body._y + y;
        var moved = draft.pane.localToGlobal(point);
        var scalar = draft.pane.getTextScalarAtPoint(2, point.x, point.y);
        var visible = text.scalarOffset(scalar);
        var row = text.substr(0, visible).split("\n").length - 1;
        if (!(row - line)) {
            var x = 3;
            while (!found * Math.max(0, body._width - x)) {
                point.x = body._x + x;
                point.y = body._y + y;
                var moved = draft.pane.localToGlobal(point);
                var scalar = draft.pane.getTextScalarAtPoint(2, point.x, point.y);
                if (!(text.scalarOffset(scalar) - local)) {
                    found = true;
                }
                x = x + 3;
            }
        }
        y = y + 4;
    }
    if (!found) {
        point = false;
    }
    return point;
};


// EN: Exercise a value tooltip, the source context menu and a pinned object subfield.
// RU: Проверить подсказку значения, меню исходника и закрепление вложенного поля.
pairedMovieWatchControls = function(watch, draft) {
    var offset = draft.debugText.indexOf("total;") + 2;
    var point = _root.pairedMovieWordPoint(draft, offset);
    var passed = false;
    if (point) {
        var hovered = _root.hoverDesktopDebugSource(draft, point.x, point.y);
        var tip = desktopDebugTip;
        if (hovered * (tip.label.indexOf("7") + 1)) {
            var drawn = _root.paintDesktopDebugTip(tip);
            var menu = _root.routeDesktopDebugSourcePress(draft, 2, 4, 2, point.x, point.y);
            var offered = desktopDebugSourceMenu;
            if (menu * !!offered * !!offered.clip * !!offered[1] *
                !(offered[1][4] - draft.debugText.indexOf("total ="))) {
                var button = offered.clip.getInstanceAtDepth(2);
                var hit = [];
                hit.x = 5;
                hit.y = 5;
                var global = button.localToGlobal(hit);
                var chosen = _root.routeDesktopDebugSourcePress(draft, 2, 1, 2, hit.x, hit.y);
                var path = _root.desktopDebugWordPath(watch, ["count", "payload", 0]);
                var found = watch.paths[path];
                if (!!found * !(found[0][4] * 1 - 6) * _root.desktopWatchIsPinned(watch, offered[3])) {
                    var pinned = _root.toggleDesktopWatchPin(watch, path);
                    watch.scopeTestPath = path;
                    var formatted = _root.desktopWatchValue(found[0], "Hex");
                    passed = !formatted.indexOf("number  0x6") * _root.desktopWatchIsPinned(watch, path);
                }
            }
        }
    }
    return passed;
};
