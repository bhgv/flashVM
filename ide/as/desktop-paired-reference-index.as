// Copyright (c) 2026 bhgv
// EN: Index available articles and recent submitted documentation queries.
// RU: Индексировать статьи и последние отправленные запросы справки.


// EN: Collect one search row per public declaration, with separate name and body keys.
// RU: Собрать по строке поиска на объявление с отдельными ключами имени и текста.
desktopReferenceIndex = function(language, ru) {
    var cache = desktopReferenceIndexes[language + "/" + ru];
    if (!cache) {
        cache = [];
        var entries = _root.desktopCodeBuiltins(language);
        var locale = _root.desktopReferenceLocale(language, ru);
        var at = 0;
        while (Math.max(0, entries.length - at)) {
            var entry = entries[at];
            if (entry[1].indexOf("keyword")) {
                var name = entry[5];
                var article = desktopCodeHelpDocs[locale + name];
                var detail = desktopReferenceDetails[locale + name];
                var text = entry[3] + " " + entry[4];
                if (detail) {
                    text = text + " " + detail[0] + " " + detail[1];
                }
                if (article) {
                    text = text + " " + article;
                }
                text = text.toLowerCase();
                var added = cache.push([name, name.toLowerCase(), text, entry[6], name + ".md"]);
            }
            at = at + 1;
        }
        if (!language.indexOf("as1") + !language.indexOf("as2")) {
            var guides = _root.indexDesktopReferenceGuides(cache, ru);
        }
        desktopReferenceIndexes[language + "/" + ru] = cache;
    }
    return cache;
};


// EN: Include shared Markdown guides in each language's full-text search.
// RU: Добавить общие руководства Markdown в полнотекстовый поиск на языке справки.
indexDesktopReferenceGuides = function(cache, ru) {
    var lines = desktopReferenceGuides[ru].split("\n");
    var at = 0;
    while (Math.max(0, lines.length - at - 1)) {
        var fields = lines[at].split("\t");
        var title = fields[0];
        var article = desktopCodeHelpDocs["source:" + fields[1]];
        var added = cache.push([title, title.toLowerCase(), article.toLowerCase(), 3, fields[1]]);
        at = at + 1;
    }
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
