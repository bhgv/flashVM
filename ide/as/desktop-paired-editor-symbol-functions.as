// Copyright (c) 2026 bhgv
// EN: Read function declarations and parameter scopes from source tokens.
// RU: Читать объявления функций и области параметров из токенов исходника.


// EN: Add a tag with authored coordinates, owner, lexical scope and optional type.
// RU: Добавить тег с координатами, владельцем, областью видимости и необязательным типом.
desktopCodeTag = function(index, token, kind, scope, type) {
    var tag = [token[0], kind, scope[0], token[3], token[2], scope[1], scope[2], type];
    if (!(token[1] - 1) * Math.max(0, 4096 - index.tags.length)) {
        var added = index.tags.push(tag);
    }
    return tag;
};


// EN: Give a named body its own owner and range. Unclosed bodies extend to EOF.
// RU: Назначить именованному телу владельца и диапазон. Незакрытое тело идёт до EOF.
desktopCodeScope = function(index, scope, name, open) {
    var tokens = index.tokens;
    var first = tokens[open];
    var last = tokens[first[4]];
    var owner = name;
    if (scope[0]) {
        owner = scope[0] + "." + name;
    }
    var end = index.length;
    if (last) {
        end = last[2];
    }
    var body = [owner, first[2], end];
    index.bodies[open] = body;
    return body;
};


// EN: Collect parameters from a balanced argument list, skipping nested defaults.
// RU: Собрать параметры из списка со скобками, пропуская вложенные значения по умолчанию.
desktopCodeArguments = function(index, open, close, scope, tag) {
    var tokens = index.tokens;
    var at = open + 1;
    var expect = true;
    while (Math.max(0, close - at)) {
        var token = tokens[at];
        if (expect * !(token[1] - 1)) {
            var type = "";
            if (!tokens[at + 1][0].indexOf(":")) {
                type = tokens[at + 2][0];
            }
            var stored = tag(index, token, "parameter", scope, type);
            expect = false;
        }
        if (!token[0].indexOf(",")) {
            expect = true;
        }
        if (Math.max(0, token[4] - at)) {
            at = token[4];
        }
        at = at + 1;
    }
};


// EN: Index a named function and its parameters when its body is recognizable.
// RU: Индексировать именованную функцию и её параметры при распознанном теле.
desktopCodeFunction = function(index, name, open, scope, helpers) {
    var tokens = index.tokens;
    var token = tokens[name];
    var close = tokens[open][4];
    var at = close + 1;
    var tag = helpers[0];
    var body = helpers[1];
    var args = helpers[2];
    var found = 0;
    if (!tokens[open][0].indexOf("(")) {
        if (Math.max(0, close - open)) {
            var trailing = tokens[at];
            while (!!trailing * Math.max(0, close + 24 - at) *
                !!trailing[0].indexOf("{") * !!trailing[0].indexOf(";") *
                !!trailing[0].indexOf("}")) {
                at = at + 1;
                trailing = tokens[at];
            }
            if (!!trailing * !trailing[0].indexOf("{")) {
                var declared = tag(index, token, "function", scope, "");
                var inside = body(index, scope, token[0], at);
                inside[1] = tokens[open][2];
                var parameters = args(index, open, close, inside, tag);
                index.parameters[open] = close;
                found = 1;
            }
        }
    }
    return found;
};
