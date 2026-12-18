// Copyright (c) 2026 bhgv
// EN: Resolve source words and their copied values without invoking guest code.
// RU: Определять слова исходника и их скопированные значения без вызовов гостя.


// EN: Identify the hit identifier or literal member and keep its lexical source offset.
// RU: Найти идентификатор или литеральный индекс под указателем и сохранить смещение.
desktopDebugSourceWord = function(editor, scalar) {
    var frame = editor.frame;
    var text = frame[2];
    var at = text.scalarOffset(scalar);
    var hit = _root.desktopDebugHitToken(editor, text, at);
    var tokens = hit[0];
    var index = hit[1];
    var token = tokens[index];
    var result = false;
    if (token) {
        var tail = index;
        var name = token[0];
        var literal = token[1] != 1 && tokens[index - 1][0] == "[" && tokens[index + 1][0] == "]";
        if (literal) {
            tail = index + 1;
        }
        var ink = editor.pane.body.colorRuns[0].charAt(text.scalarCount(0, token[2]));
        if (literal || (token[1] == 1 && ink * 1 <= 1)) {
            var path = _root.desktopDebugTokenPath(tokens, tail);
            if (path || !literal) {
                var owner = _root.desktopDebugPathOwner(path[1]);
                var prefix = tokens[index - 1][0];
                var unknownReceiver = !path && (prefix == "." || prefix == "->");
                result = [name, owner, frame[5][0] + token[2], path[0] || [], unknownReceiver];
            }
        }
    }
    return result;
};


// EN: Find an exact own field by display name in the copied parent.
// RU: Найти собственное поле по точному имени в скопированном узле.
desktopDebugOwnField = function(watch, parent, name) {
    var rows = watch.parents[parent];
    var at = 0;
    var found = false;
    while (!found && at < rows.length) {
        var row = rows[at];
        if (row[3] == name) {
            found = row;
        }
        at = at + 1;
    }
    return found;
};


// EN: Resolve a qualified word against frame locals first, then the current clip's own fields.
// RU: Искать составное имя сначала в локальных значениях, затем в собственных полях клипа.
desktopDebugWordPath = function(watch, word) {
    var names = word[3];
    if (word.length < 4) {
        var name = word[0];
        if (word[1]) {
            name = word[1] + "." + name;
        }
        names = name.split(".");
    }
    var path = "f0";
    var field = false;
    if (names.length) {
        field = _root.desktopDebugOwnField(watch, "f0", names[0]);
        if (!field || names[0] == "this") {
            var target = _root.desktopDebugOwnField(watch, "f0", "target");
            field = _root.desktopDebugOwnField(watch, target[1], names[0]);
            if (field) {
                path = path + "/" + target[5];
            }
            if (names[0] == "this") {
                field = target;
            }
        }
    }
    var at = 1;
    while (field && at < names.length) {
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
    while (editor.codeTagRevision == editor.frame[6] && at < tags.length) {
        var tag = tags[at];
        var same = tag[0] == word[0];
        var visible = tag[5] <= word[2] && word[2] < tag[6];
        var qualified = owner && _root.desktopCodeMatchesOwner(owner, tag[2]);
        if (same && (qualified || (visible && !word[1] && !word[4]))) {
            if (tag[5] > scope) {
                best = tag;
                scope = tag[5];
                ties = 0;
            } else {
                if (scope == tag[5]) {
                    ties = ties + 1;
                }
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
    var entry = false;
    if (!word[4]) {
        entry = _root.desktopCodeBuiltinEntry(editor.language, name);
    }
    if (!entry && owner) {
        var type = _root.desktopCodeResolveOwner(owner, editor.codeTags, word[2], editor.language);
        entry = _root.desktopCodeBuiltinEntry(editor.language, type + "." + word[0]);
    }
    return entry;
};
