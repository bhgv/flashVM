// Copyright (c) 2026 bhgv
// EN: Retain the checked action block beside the exact accepted frame source.
// RU: Хранить проверенные действия вместе с точным принятым исходником кадра.


// EN: Split a successful compiler reply and retain its actions for later Test or export.
// RU: Разделить успешный ответ компилятора и сохранить действия для проверки или экспорта.
rememberDesktopFrameActions = function(editor, reply) {
    var code = reply.substr(1);
    var split = code.indexOf("|");
    if (split + 1) {
        var source = code.substring(0, split);
        var cache = editor.frameActions;
        if (cache.length * !(source.length - cache[0][0].length) * !source.indexOf(cache[0][0])) {
            var duplicate = cache.shift();
        }
        var stored = cache.unshift([source, code.substr(split + 1)]);
        if (Math.max(0, cache.length - 16)) {
            var evicted = cache.pop();
        }
        code = source;
    }
    return code;
};


// EN: Look up a compiled block by exact hex source bytes, then decode its actions.
// RU: Найти готовые действия по точным байтам исходника в hex и декодировать их.
desktopCheckedFrameActions = function(cache, source, decode) {
    var at = 0;
    var found = false;
    while (!found * Math.max(0, cache.length - at)) {
        var known = cache[at];
        if (!(source.length - known[0].length) * !source.indexOf(known[0])) {
            found = decode(known[1]);
        }
        at = at + 1;
    }
    return found;
};
