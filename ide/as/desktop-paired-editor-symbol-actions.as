// Copyright (c) 2026 bhgv
// EN: Recognize ActionScript declarations and file references in incomplete source.
// RU: Распознавать объявления ActionScript и ссылки на файлы в незавершённом коде.


// EN: Collect a var/const statement. Types can come from an annotation or new Type.
// RU: Собрать объявления var/const. Тип берётся из аннотации либо new Type.
desktopCodeASVariables = function(index, at, scope, kind, tag) {
    var tokens = index.tokens;
    var name = tokens[at];
    var terminators = "|;|,|}|)|";
    while (!!name * !(name[1] - 1)) {
        var next = at + 1;
        var type = "";
        if (!tokens[next][0].indexOf(":")) {
            type = tokens[next + 1][0];
            next = next + 2;
        }
        if (!type * !tokens[next][0].indexOf("=") * !tokens[next + 1][0].indexOf("new")) {
            type = tokens[next + 2][0];
        }
        var record = tag(index, name, kind, scope, type);
        var token = tokens[next];
        while (!!token[0] * !Math.max(0, token[3] - name[3]) *
            !(terminators.indexOf("|" + token[0] + "|") + 1)) {
            next = Math.max(next, token[4]) + 1;
            token = tokens[next];
        }
        name = false;
        if (!!token * !token[0].indexOf(",")) {
            at = next + 1;
            name = tokens[at];
        }
    }
};


// EN: Collect an explicit quoted include or one AS3 imported package member.
// RU: Собрать явный include в кавычках либо импортированный член пакета AS3.
desktopCodeASReference = function(index, at, include) {
    var tokens = index.tokens;
    var first = tokens[at];
    if (include * !(first[1] - 2)) {
        var word = first[0];
        if (Math.max(0, word.length - 2) * !(word.charCodeAt(0) - word.charCodeAt(word.length - 1))) {
            var stored = index.includes.push([word.substring(1, word.length - 1), 0]);
        }
    }
    if (!include * !(first[1] - 1)) {
        var name = first[0];
        var next = at + 1;
        while (!tokens[next][0].indexOf(".") * !(tokens[next + 1][1] - 1)) {
            name = name + "/" + tokens[next + 1][0];
            next = next + 2;
        }
        if (!!name * !!tokens[next][0].indexOf(".")) {
            var stored = index.includes.push([name + ".as", 1]);
        }
    }
};


// EN: Interpret an ActionScript declaration head and reserve any named body.
// RU: Разобрать начало объявления ActionScript и отметить именованное тело.
desktopCodeASDeclaration = function(index, at, scope, hooks) {
    var tokens = index.tokens;
    var keyword = tokens[at][0];
    var name = tokens[at + 1];
    var tag = hooks[0];
    var body = hooks[1];
    var func = hooks[3];
    var variables = hooks[4];
    var reference = hooks[5];
    var data = "|var|const|";
    var containers = "|class|interface|package|namespace|";
    var references = "|include|import|";
    var bodyEnd = "|{|;|}|";
    if (!keyword.indexOf("function") * !(keyword.length - 8)) {
        var nameAt = at + 1;
        if (!(name[0].length - 3) * (!name[0].indexOf("get") + !name[0].indexOf("set")) *
            !(tokens[at + 2][1] - 1)) {
            nameAt = at + 2;
        }
        var found = func(index, nameAt, nameAt + 1, scope, hooks);
        if (!found * !(tokens[nameAt][1] - 1)) {
            var added = tag(index, tokens[nameAt], "function", scope, "");
        }
    }
    if (data.indexOf("|" + keyword + "|") + 1) {
        var kind = "variable";
        if (!keyword.indexOf("const")) {
            kind = "constant";
        }
        var declared = variables(index, at + 1, scope, kind, tag);
    }
    if (containers.indexOf("|" + keyword + "|") + 1) {
        var stored = tag(index, name, keyword, scope, "");
        var open = at + 2;
        while (!!tokens[open] * Math.max(0, at + 48 - open) *
            !(bodyEnd.indexOf("|" + tokens[open][0] + "|") + 1)) {
            open = open + 1;
        }
        if (!!tokens[open] * !tokens[open][0].indexOf("{")) {
            var reserved = body(index, scope, name[0], open);
        }
    }
    if (references.indexOf("|" + keyword + "|") + 1) {
        var added = reference(index, at + 1, !keyword.indexOf("include"));
    }
};
