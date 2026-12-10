// Copyright (c) 2026 bhgv
// EN: Handle one ordered editor command on its private worker state.
// RU: Обработать команду редактора на частном состоянии потока.


// EN: Return a viewport or a bounded response from an immutable frozen revision.
// RU: Вернуть вид либо ограниченный ответ по неизменяемой ревизии.
runDesktopEditorCommand = function(model, next, edit, navigation, project, search) {
    var handled = next[0];
    var result = [];
    var action = next[1];
    var view = true;
    if (action == "key") {
        edit(next[2], next[3], next[4], next[5]);
        navigation(next[2], next[3], next[4]);
    }
    if (action == "keys") {
        var operations = next[2];
        var index = 0;
        while (index < operations.length) {
            var key = operations[index];
            var nextKey = index;
            if (key[1] == 0 && model.anchor == model.caret && index + 1 < operations.length) {
                nextKey = model.insertKeys(operations, index);
            }
            if (nextKey == index) {
                edit(key[1], key[2], key[3], key[4]);
                navigation(key[1], key[2], key[3]);
                nextKey = index + 1;
            }
            index = nextKey;
        }
    }
    if (!action.indexOf("rows")) {
        model.rows = next[2];
        if (next[3]) {
            var applied = model.reveal();
        }
    }
    if (!action.indexOf("scroll") * !(action.length - 6)) {
        var moved = model.scrollTo(model.line + next[2]);
    }
    if (!action.indexOf("scrollTo")) {
        var moved = model.scrollTo(next[2]);
    }
    if (!action.indexOf("point")) {
        var position = next[2] + model.units(model.text.substr(next[2]), next[3]);
        model.column = 0 - 1;
        var placed = model.move(position, next[4]);
    }
    if (!action.indexOf("select")) {
        model.anchor = model.units(model.text, next[2]);
        var selected = model.move(model.units(model.text, next[3]), true);
    }
    if (!action.indexOf("tagJump") * !(model.change - next[2])) {
        var moved = model.move(next[3], false);
    }
    if (!action.indexOf("debugLine") * !(model.change - next[2])) {
        var point = model.sourcePoint(next[3], next[4]);
        if (point + 1) {
            model.column = 0 - 1;
            var moved = model.move(point, false);
        }
    }
    if (!action.indexOf("complete") * !(model.change - next[2]) *
        !(model.caret - next[4]) * !(model.anchor - model.caret)) {
        var inserted = model.replace(next[3], next[4], next[5], false);
    }
    if (!action.indexOf("freeze")) {
        model.frozen = model.text;
        result = [handled, "frozen", model.frozen.length, model.scalars(model.frozen, 0, model.anchor),
            model.scalars(model.frozen, 0, model.caret), model.change];
        view = false;
    }
    if (!action.indexOf("part")) {
        var end = Math.min(model.frozen.length, next[2] + 2048);
        if (Math.max(0, model.frozen.length - end)) {
            end = end - model.low(model.frozen.charCodeAt(end));
        }
        result = [handled, "part", model.frozen.substring(next[2], end), end];
        view = false;
    }
    if (!action.indexOf("analysis")) {
        model.analysisText = model.text;
        result = [handled, "analysis", model.analysisText.length, model.change];
        view = false;
    }
    if (!action.indexOf("analysisPart")) {
        var end = Math.min(model.analysisText.length, next[2] + 8192);
        if (Math.max(0, model.analysisText.length - end)) {
            end = end - model.low(model.analysisText.charCodeAt(end));
        }
        result = [handled, "analysisPart", model.analysisText.substring(next[2], end), end];
        if (!(end - model.analysisText.length)) {
            model.analysisText = "";
        }
        view = false;
    }
    if (!action.indexOf("snapshot")) {
        // EN/RU: Bound the copied whole buffer in UTF-16 units. / Ограничить копию буфера в единицах UTF-16.
        var text = "";
        var admitted = !Math.max(0, model.text.length - next[2]);
        if (admitted) {
            text = model.text;
        }
        result = [handled, "snapshot", text, admitted, model.change];
        view = false;
    }
    if (!action.indexOf("copy")) {
        var first = Math.min(model.anchor, model.caret);
        var last = Math.max(model.anchor, model.caret);
        var copied = model.text.substring(first, last);
        if (!Math.max(0, copied.length - 12000)) {
            if (next[2] * copied.length) {
                var removed = model.replace(first, last, "", false);
            }
            result = [handled, "copy", copied];
        } else {
            result = [handled, "notice", "Selection exceeds the local clipboard limit", project(model, handled)];
        }
        view = false;
    }
    if (view) {
        var status = "";
        if (!action.indexOf("search")) {
            status = search(model, next[2], next[3], next[4]);
        }
        result = project(model, handled);
        if (status) {
            result = [handled, "notice", status, result];
        }
    }
    return result;
};
