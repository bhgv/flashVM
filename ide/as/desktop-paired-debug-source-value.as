// Copyright (c) 2026 bhgv
// EN: Resolve source words and their copied values without invoking guest code.
// RU: Определять слова исходника и их скопированные значения без вызовов гостя.


// EN: Identify a word and its dotted receiver at the editor's visible scalar hit.
// RU: Определить слово и его владельца через точку в видимых скалярах редактора.
desktopDebugSourceWord = function(editor, scalar) {
    var frame = editor.frame;
    var text = frame[2];
    var at = text.scalarOffset(scalar);
    var first = at;
    var end = at;
    while (Math.max(0, first) * _root.desktopCodeName(text.charCodeAt(first - 1), false)) {
        first = first - 1;
    }
    while (Math.max(0, text.length - end) * _root.desktopCodeName(text.charCodeAt(end), false)) {
        end = end + 1;
    }
    var name = text.substring(first, end);
    var result = false;
    var ink = frame[4].charAt(text.scalarCount(0, first));
    var literal = !!Math.max(0, ink * 1 - 1);
    if (!literal * name.length * _root.desktopCodeName(name.charCodeAt(0), true)) {
        var before = first;
        while (Math.max(0, before) * (!(text.charCodeAt(before - 1) - 46) +
            _root.desktopCodeName(text.charCodeAt(before - 1), false))) {
            before = before - 1;
        }
        var owner = text.substring(before, Math.max(before, first - 1));
        result = [name, owner, frame[5][0] + first];
    }
    return result;
};


// EN: Find an exact own field by display name in the copied parent.
// RU: Найти собственное поле по точному имени в скопированном узле.
desktopDebugOwnField = function(watch, parent, name) {
    var rows = watch.parents[parent];
    var at = 0;
    var found = false;
    while (!found * Math.max(0, rows.length - at)) {
        var row = rows[at];
        if (!row[3].indexOf(name) * !(row[3].length - name.length)) {
            found = row;
        }
        at = at + 1;
    }
    return found;
};


// EN: Resolve a qualified word against frame locals first, then the current clip's own fields.
// RU: Искать составное имя сначала в локальных значениях, затем в собственных полях клипа.
desktopDebugWordPath = function(watch, word) {
    var name = word[0];
    if (word[1]) {
        name = word[1] + "." + name;
    }
    var names = name.split(".");
    var field = _root.desktopDebugOwnField(watch, "f0", names[0]);
    var path = "f0";
    if (!field + !names[0].indexOf("this") * !(names[0].length - 4)) {
        var target = _root.desktopDebugOwnField(watch, "f0", "target");
        field = _root.desktopDebugOwnField(watch, target[1], names[0]);
        if (field) {
            path = path + "/" + target[5];
        }
        if (!names[0].indexOf("this") * !(names[0].length - 4)) {
            field = target;
        }
    }
    var at = 1;
    while (!!field * Math.max(0, names.length - at)) {
        path = path + "/" + field[5];
        field = _root.desktopDebugOwnField(watch, field[1], names[at]);
        at = at + 1;
    }
    var result = "";
    if (field) {
        path = path + "/" + field[5];
        if (watch.paths[path]) {
            result = path;
        }
    }
    return result;
};


// EN: Find the closest unambiguous declaration in the current revision's lexical scope.
// RU: Найти ближайшее однозначное объявление в лексической области текущей ревизии.
desktopDebugWordDeclaration = function(editor, word) {
    var tags = editor.codeTags;
    var owner = _root.desktopCodeResolveOwner(word[1], tags, word[2], editor.language);
    var best = false;
    var scope = 0 - 1;
    var ties = 0;
    var at = 0;
    while (!(editor.codeTagRevision - editor.frame[6]) * Math.max(0, tags.length - at)) {
        var tag = tags[at];
        var same = !tag[0].indexOf(word[0]) * !(tag[0].length - word[0].length);
        var visible = !Math.max(0, tag[5] - word[2]) * Math.max(0, tag[6] - word[2]);
        var qualified = !!owner * _root.desktopCodeMatchesOwner(owner, tag[2]);
        if (same * (qualified + visible * !word[1])) {
            if (Math.max(0, tag[5] - scope)) {
                best = tag;
                scope = tag[5];
                ties = 0;
            } else {
                ties = ties + !(scope - tag[5]);
            }
        }
        at = at + 1;
    }
    if (ties) {
        best = false;
    }
    return best;
};


// EN: Look up a standard symbol by full name or by the receiver's authored type.
// RU: Найти стандартный символ по полному имени либо по типу владельца.
desktopDebugWordHelp = function(editor, word) {
    var name = word[0];
    var owner = word[1];
    if (owner) {
        name = owner + "." + name;
    }
    var entry = _root.desktopCodeBuiltinEntry(editor.language, name);
    if (!entry * !!owner) {
        var type = _root.desktopCodeResolveOwner(owner, editor.codeTags, word[2], editor.language);
        entry = _root.desktopCodeBuiltinEntry(editor.language, type + "." + word[0]);
    }
    return entry;
};
