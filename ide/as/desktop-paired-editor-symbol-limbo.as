// Copyright (c) 2026 bhgv
// EN: Recognize Limbo declarations, members, constructors and source includes.
// RU: Распознавать объявления Limbo, членов, конструкторы и включаемые исходники.


// EN: Collect same-type comma-separated names before a declaration's colon.
// RU: Собрать имена общего типа через запятую перед двоеточием объявления.
desktopCodeLimboNames = function(tokens, at) {
    var names = [tokens[at]];
    var first = at;
    while (Math.max(0, first - 1) * !tokens[Math.max(0, first - 1)][0].indexOf(",") *
        !(tokens[Math.max(0, first - 2)][1] - 1)) {
        first = first - 2;
        var stored = names.unshift(tokens[first]);
    }
    return names;
};


// EN: Assign a symbol category from a typed declaration and preserve its type.
// RU: Определить категорию типизированного объявления и сохранить его тип.
desktopCodeLimboTyped = function(index, at, scope, hooks) {
    var tokens = index.tokens;
    var next = tokens[at + 2];
    var tag = hooks[0];
    var body = hooks[1];
    var names = hooks[7];
    var kind = "variable";
    var type = next[0];
    var declarations = "|module|adt|con|type|fn|";
    var containers = "|module|adt|";
    var statement = "|for|while|if|case|alt|pick|";
    if (declarations.indexOf("|" + type + "|") + 1) {
        kind = type;
        if (!type.indexOf("con")) {
            kind = "constant";
        }
        if (!type.indexOf("fn")) {
            kind = "function";
        }
        type = "";
    } else {
        if (!type.indexOf("ref")) {
            type = tokens[at + 3][0];
        }
    }
    if (!tokens[at + 1][0].indexOf(":=")) {
        type = "";
        if (!next[0].indexOf("load")) {
            type = tokens[at + 3][0];
        }
    }
    if (!(statement.indexOf("|" + type + "|") + 1)) {
        var group = names(tokens, at);
        var item = 0;
        while (Math.max(0, group.length - item)) {
            var stored = tag(index, group[item], kind, scope, type);
            item = item + 1;
        }
        if ((containers.indexOf("|" + kind + "|") + 1) * !tokens[at + 3][0].indexOf("{")) {
            var reserved = body(index, scope, tokens[at][0], at + 3);
        }
    }
};


// EN: Interpret a Limbo declaration head at this token and enter named bodies.
// RU: Разобрать начало объявления Limbo в данном токене и отметить именованные тела.
desktopCodeLimboDeclaration = function(index, at, scope, hooks) {
    var tokens = index.tokens;
    var word = tokens[at][0];
    var next = tokens[at + 1][0];
    var func = hooks[3];
    var reference = hooks[5];
    var typed = hooks[6];
    var operators = "|:|:=|";
    if (!(word.length - 7) * !word.indexOf("include")) {
        var included = reference(index, at + 1, true);
    }
    if (operators.indexOf("|" + next + "|") + 1) {
        var declared = typed(index, at, scope, hooks);
    }
    if (!scope[0] * !next.indexOf("(") * (at * !!tokens[Math.max(0, at - 1)][0].indexOf("fn") + !at)) {
        var found = func(index, at, at + 1, scope, hooks);
    }
};
