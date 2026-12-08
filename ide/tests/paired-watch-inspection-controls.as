// Copyright (c) 2026 bhgv
// EN: Exercise compiled source paths and the graph finder through the visible UI model.
// RU: Проверить пути исходников и поиск по графу через состояние видимого интерфейса.


// EN: Resolve the selected token using the ordinary source helper and the real stop.
// RU: Найти выбранный токен штатным помощником исходника по реальной остановке.
pairedWatchSourcePath = function(watch, draft, fragment, offset) {
    var frame = draft.frame;
    var text = frame[2];
    var start = text.indexOf(fragment);
    var result = "";
    if (start >= 0) {
        var scalar = text.scalarCount(0, start + offset);
        var word = _root.desktopDebugSourceWord(draft, scalar);
        result = _root.desktopDebugWordPath(watch, word);
    }
    return result;
};


// EN: Require named, numeric and bracketed string paths, with no fallthrough from a call.
// RU: Проверить имена, числовые и строковые индексы без перехода с результата вызова.
checkPairedWatchSource = function(watch, draft) {
    var fieldPath = _root.pairedWatchSourcePath(watch, draft, "rows[0].value", 9);
    var arrayPath = _root.pairedWatchSourcePath(watch, draft, "rows[0].value", 5);
    var quotedPath = _root.pairedWatchSourcePath(watch, draft, "rows[0][\"a.b\"]", 11);
    var editor = [];
    editor.language = "as2";
    editor.frame = ["", "", "getRows()[0].value", "", "", [0]];
    var computed = _root.desktopDebugSourceWord(editor, 14);
    var evaluated = _root.desktopDebugWordPath(watch, computed);
    var valid = fieldPath && arrayPath && quotedPath && !evaluated &&
        watch.paths[fieldPath][0][4] == "7" &&
        watch.paths[quotedPath][0][4] == "clock label" &&
        watch.paths[arrayPath][0][3] == "[0]";
    if (valid) {
        watch.testArray = arrayPath;
        watch.testField = fieldPath;
        watch.testQuoted = quotedPath;
        watch.testRemoved = _root.pairedWatchSourcePath(watch, draft, "rows[0].old", 9);
    }
    return valid && !!watch.testRemoved;
};


// EN: Use the painted magnifier and suggestions, then copy the quoted field via its painted menu.
// RU: Пройти через лупу и подсказки, затем скопировать строковое поле через видимое меню.
checkPairedWatchFinder = function(watch, pane) {
    var opened = _root.showDesktopWatchPin(watch, watch.testArray);
    var drawn = _root.paintDesktopWatchPane(watch, pane, pane.details, []);
    var search = watch.displaySearch;
    var point = [];
    point.x = 7;
    point.y = 7;
    var mapped = search.icon.localToGlobal(point);
    var pressed = _root.desktopWatchClick(watch, pane, point.x, point.y);
    var typed = _root.handleDesktopSymbolSearchKey(4, 0, 0, "clock label", false);
    var chosen = _root.handleDesktopSymbolSearchKey(1, 13, 1, "", false);
    var pin = watch.selectedDisplay;
    var passed = false;
    if (opened && typed && chosen && !search.open && pin[0] == watch.testQuoted) {
        var point = [];
        point.x = pin.position[0] + 30;
        point.y = pin.position[1] + desktopWatchDisplayTitle + 6;
        var mapped = pane.watch.displayViewport.world.localToGlobal(point);
        var opened = _root.openDesktopWatchRowMenu(watch, pane.watch, point.x, point.y);
        var labels = watch.menu[1];
        var at = 0;
        while (at < labels.length && labels[at] != "Copy value") {
            at = at + 1;
        }
        var drawn = _root.paintDesktopWatchPane(watch, pane, pane.details, []);
        var option = pane.watch.rowMenu.getInstanceAtDepth(at + 1);
        if (option) {
            var point = [];
            point.x = 8;
            point.y = 8;
            var mapped = option.localToGlobal(point);
            var copied = _root.chooseDesktopWatchMenu(watch, pane.watch, point.x, point.y);
            var formatted = copied && desktopEditorClipboard == "\"clock label\"";
            var row = watch.displayCards[watch.displayCards.length - 1][1][0];
            var copied = _root.applyDesktopWatchRowAction(watch, row, "Copy path", pane.watch);
            passed = formatted && desktopEditorClipboard.indexOf("rows[0][\"a.b\"]") >= 0;
        }
    }
    return passed;
};


// EN: An incomplete copy must never turn an absent member into a deletion.
// RU: Неполная копия не должна превращать отсутствующее поле в удалённое.
checkPairedWatchPartial = function() {
    var probe = [];
    probe.path = "proof.as2";
    probe.unit = 1;
    probe.stack = [[[false, "-", "interpreter", "proof", ""]]];
    var first = _root.desktopWatchIndex(probe, "f0 o1 object 76 -;o1 - number 6f6c64 3431;!0001");
    var sampled = _root.sampleDesktopWatch(probe);
    var truncated = _root.desktopWatchIndex(probe, "f0 o1 object 76 -");
    var sampled = _root.sampleDesktopWatch(probe);
    var unknown = !probe.removed["f0/76/6f6c64"];
    var complete = _root.desktopWatchIndex(probe, "f0 o1 object 76 -;!0001");
    var sampled = _root.sampleDesktopWatch(probe);
    return unknown && !probe.removed["f0/76/6f6c64"];
};


// EN: Toggle numeric formats on the same captured field and measure its rendered card.
// RU: Переключить форматы одного поля снимка и измерить его карточку.
checkPairedWatchRadix = function(watch, draft) {
    var path = _root.pairedWatchSourcePath(watch, draft, "rows[0].fraction", 10);
    var pin = [path, "fraction", watch.paths[path][2]];
    var rows = _root.desktopWatchDisplayRows(watch, pin);
    var row = rows[0];
    var decimal = _root.desktopWatchRowValue(watch, row);
    var width = _root.desktopWatchCardWidth(watch, pin, rows, 480);
    var changed = _root.applyDesktopWatchRowAction(watch, row, "Hex", false);
    var hex = _root.desktopWatchRowValue(watch, row);
    var changed = _root.applyDesktopWatchRowAction(watch, row, "Binary", false);
    var binary = _root.desktopWatchRowValue(watch, row);
    var binaryWidth = _root.desktopWatchCardWidth(watch, pin, rows, 480);
    var changed = _root.applyDesktopWatchRowAction(watch, row, "Decimal", false);
    return decimal == "number  429.5" && width < 130 && hex == "number  0x1ad.8" &&
        binary == "number  0b110101101.1" && binaryWidth > width &&
        _root.desktopWatchRowValue(watch, row) == decimal;
};
