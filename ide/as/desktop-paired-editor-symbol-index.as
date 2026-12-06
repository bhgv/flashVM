// Copyright (c) 2026 bhgv
// EN: Produce a declaration index and unresolved includes from copied source.
// RU: Строить индекс объявлений и перечень включений из копии исходника.


// EN: Walk tokens, keeping the innermost known owner and exact scope bounds.
// RU: Обходить токены с ближайшим известным владельцем и границами области.
desktopCodeIndex = function(source, language, lexer, frontends, hooks) {
    var lex = lexer[0];
    var limbo = !language.indexOf("limbo");
    var tokens = lex(source, limbo, lexer[1], lexer[2]);
    var count = tokens.length;
    // EN: Keep finite production lookahead defined while a declaration is being typed.
    // RU: Сохранять конечный просмотр вперёд при незавершённом объявлении.
    var padding = 0;
    while (Math.max(0, 52 - padding)) {
        var empty = tokens.push(["", 0, source.length, 0, 0 - 1]);
        padding = padding + 1;
    }
    var index = [];
    index.tags = [];
    index.includes = [];
    index.bodies = [];
    index.parameters = [];
    index.tokens = tokens;
    index.length = source.length;
    var scopes = [["", 0, source.length]];
    var declaration = frontends[limbo * 1];
    var at = 0;
    while (Math.max(0, count - at) * Math.max(0, 4096 - index.tags.length)) {
        var token = tokens[at];
        var scope = scopes[scopes.length - 1];
        while (Math.max(0, scopes.length - 1) * !Math.max(0, scope[2] - token[2])) {
            var popped = scopes.pop();
            scope = scopes[scopes.length - 1];
        }
        if (!token[0].indexOf("{")) {
            var body = index.bodies[at];
            if (!body) {
                var end = source.length;
                if (Math.max(0, token[4] - at)) {
                    var close = tokens[token[4]];
                    end = close[2];
                }
                body = [scope[0], token[2], end];
            }
            var entered = scopes.push(body);
        }
        if (!(token[1] - 1)) {
            var indexed = declaration(index, at, scope, hooks);
        }
        if (index.parameters[at]) {
            at = index.parameters[at];
        }
        at = at + 1;
    }
    return [index.tags, index.includes];
};
