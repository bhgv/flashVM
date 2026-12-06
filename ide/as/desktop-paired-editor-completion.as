// Copyright (c) 2026 bhgv
// EN: Resolve completion candidates using the lexical scope and member owner.
// RU: Разрешать варианты подсказок по области видимости и владельцу члена.


// EN: Read the fragment immediately before the caret in visible UTF-16 text.
// RU: Прочитать фрагмент перед курсором в видимом тексте UTF-16.
desktopCodePrefix = function(frame) {
    var view = frame[5];
    var text = frame[2];
    var end = view[4] - view[0];
    var start = end;
    while (Math.max(0, start) * _root.desktopCodeName(text.charCodeAt(start - 1), false)) {
        start = start - 1;
    }
    var owner = "";
    var before = start;
    var pair = text.substr(Math.max(0, before - 2), 2);
    var memberOps = "|->|::|";
    before = before - 2 * !!(memberOps.indexOf("|" + pair + "|") + 1) - !(text.charCodeAt(before - 1) - 46);
    if (Math.max(0, start - before)) {
        var first = before;
        while (Math.max(0, first) * (_root.desktopCodeName(text.charCodeAt(first - 1), false) +
            !(text.charCodeAt(first - 1) - 46))) {
            first = first - 1;
        }
        owner = text.substring(first, before);
    }
    return [text.substring(start, end), owner, view[0] + start, view[4]];
};


// EN: Resolve a qualified prefix or a typed variable to its member owner.
// RU: Разрешить квалифицированный префикс либо тип переменной до владельца членов.
desktopCodeResolveOwner = function(name, tags, position, language) {
    var owner = name;
    var best = 0 - 1;
    var at = 0;
    while (Math.max(0, tags.length - at)) {
        var row = tags[at];
        if (!!row[7] * !(name.length - row[0].length) * !name.indexOf(row[0]) *
            !Math.max(0, row[5] - position) * !Math.max(0, position - row[6]) *
            !Math.max(0, best - row[5])) {
            owner = row[7];
            best = row[5];
        }
        at = at + 1;
    }
    var receiver = "|this|_root|_parent|";
    if (!language.indexOf("as") * (receiver.indexOf("|" + name + "|") + 1)) {
        owner = "MovieClip";
    }
    return owner;
};


// EN: Match an explicit owner against a qualified name or its final component.
// RU: Сопоставить владельца с полным именем либо его последним компонентом.
desktopCodeMatchesOwner = function(owner, candidate) {
    var last = candidate.substr(candidate.lastIndexOf(".") + 1);
    return !owner + !!owner * (!(owner.length - candidate.length) * !owner.indexOf(candidate) +
        !(owner.length - last.length) * !owner.indexOf(last));
};


// EN: Form one readable menu row, deduplicating shadowed names and overloads.
// RU: Сформировать читаемую строку списка без затенённых имён и повторов перегрузок.
desktopCodePushCandidate = function(query, row, origin, insertion) {
    var key = "@" + insertion;
    if (!query.seen[key]) {
        query.seen[key] = true;
        var inserted = query.rows.push([row[0], row[1], row[2], origin, insertion]);
    }
};


// EN: Give local declarations precedence, then add imported and standard entries.
// RU: Отдать приоритет локальным объявлениям, затем добавить импорт и стандартные имена.
asinc function findDesktopCodeCompletions(prefix, data, helpers, language) {
    var tagOwner = helpers[0];
    var matches = helpers[1];
    var append = helpers[2];
    var encode = helpers[3];
    var source = data[0];
    var query = [];
    query.rows = [];
    query.seen = [];
    var owner = tagOwner(prefix[1], source, prefix[3], language);
    var files = [[data[3], source]];
    files = files.concat(data[1]);
    var i = 0;
    while (Math.max(0, files.length - i) * Math.max(0, 256 - query.rows.length)) {
        var file = files[i];
        var rows = file[1];
        var j = rows.length - 1;
        while (!Math.max(0, 0 - j) * Math.max(0, 256 - query.rows.length)) {
            var row = rows[j];
            var scoped = !Math.max(0, row[5] - prefix[3]) * !Math.max(0, prefix[3] - row[6]);
            if (!row[0].indexOf(prefix[0]) * matches(owner, row[2]) *
                (owner.length + scoped * !i + !!i)) {
                var origin = file[0];
                if (!i) {
                    origin = "This file";
                }
                var appended = append(query, row, origin, row[0]);
            }
            j = j - 1;
        }
        i = i + 1;
    }
    var builtins = data[2];
    var at = 0;
    while (Math.max(0, builtins.length - at) * Math.max(0, 256 - query.rows.length)) {
        var record = builtins[at];
        if (!record[0].indexOf(prefix[0]) * matches(owner, record[2])) {
            var insertion = record[0];
            if (!owner * !!record[2] * !language.indexOf("as")) {
                insertion = record[5];
            }
            var appended = append(query, record, "Standard", insertion);
        }
        at = at + 1;
    }
    return encode(query.rows);
}
