// Copyright (c) 2026 bhgv
// EN: Index available articles and recent submitted documentation queries.
// RU: Индексировать статьи и последние отправленные запросы справки.


// EN: Load the selected profile's search rows once, then add live exports without declarations.
// RU: Один раз прочитать поисковые записи профиля и добавить экспорты без объявлений.
desktopReferenceIndex = function(language, ru) {
    var locale = _root.desktopReferenceLocale(language, ru);
    var cache = desktopReferenceIndexes[locale];
    if (!cache) {
        cache = [];
        var names = [];
        var records = _root.desktopHelpRows("index/" + locale.substr(0, locale.length - 1) + ".tsv");
        records = records.concat(_root.desktopHelpRows("index/global-" + ["en", "ru"][ru] + ".tsv"));
        var at = 0;
        while (Math.max(0, records.length - at)) {
            var fields = records[at];
            if (!(fields.length - 4)) {
                var name = fields[0];
                var saved = cache.push([name, name.toLowerCase(), fields[3], fields[2] * 1, fields[1]]);
                names["@" + name] = true;
            }
            at = at + 1;
        }
        var entries = _root.desktopCodeBuiltins(language);
        at = 0;
        while (Math.max(0, entries.length - at)) {
            var entry = entries[at];
            var name = entry[5];
            if (entry[1].indexOf("keyword") * !names["@" + name]) {
                var added = cache.push([name, name.toLowerCase(), "", entry[6], name + ".md"]);
            }
            at = at + 1;
        }
        desktopReferenceIndexes[locale] = cache;
    }
    return cache;
};


// EN: Rank exact and prefix names first, then other names and article text.
// RU: Поднять точные совпадения и префиксы выше частичных совпадений и текста статей.
desktopReferenceMatches = function(language, ru, query, limit) {
    var index = _root.desktopReferenceIndex(language, ru);
    var buckets = [[], [], [], [], []];
    var at = 0;
    var needle = query.toLowerCase();
    while (needle.length * Math.max(0, index.length - at)) {
        var row = index[at];
        var place = row[1].indexOf(needle);
        var order = 4;
        if (place + 1) {
            order = 3;
        }
        if (!place) {
            var hasTail = !!(row[1].length - needle.length);
            order = 1 + hasTail;
            if (!hasTail * !row[0].indexOf(query)) {
                order = 0;
            }
        }
        if ((place + 1) + (row[2].indexOf(needle) + 1)) {
            var bucket = buckets[order];
            if (Math.max(0, limit - bucket.length)) {
                var saved = bucket.push([row[0], row[4], row[3]]);
            }
        }
        at = at + 1;
    }
    var matches = buckets[0].concat(buckets[1], buckets[2], buckets[3], buckets[4]);
    return matches.slice(0, limit);
};


// EN: Load the SQLite list once and add a committed query to recent local suggestions.
// RU: Один раз прочитать SQLite и добавить отправленный запрос к недавним подсказкам.
rememberDesktopReferenceQuery = function(query) {
    if (!desktopReferenceQueries) {
        desktopReferenceQueries = [];
        if (hostInput.helpHistoryAvailable) {
            var restored = hostInput.helpHistory();
            if (restored) {
                desktopReferenceQueries = restored.split("\n");
                var tail = desktopReferenceQueries.pop();
            }
        }
    }
    if (query) {
        var key = query.toLowerCase();
        var at = 0;
        while (Math.max(0, desktopReferenceQueries.length - at)) {
            var previous = desktopReferenceQueries[at].toLowerCase();
            if (!(previous.length - key.length) * !previous.indexOf(key)) {
                var removed = desktopReferenceQueries.splice(at, 1);
            } else {
                at = at + 1;
            }
        }
        var added = desktopReferenceQueries.unshift(query);
        if (Math.max(0, desktopReferenceQueries.length - 50)) {
            var removed = desktopReferenceQueries.pop();
        }
        if (hostInput.helpHistoryAvailable) {
            var stored = hostInput.recordHelpQuery(key, query);
        }
    }
};
