// Copyright (c) 2026 bhgv
// EN: Share the live symbol finder between source shelves and Watch.
// RU: Использовать один поиск с подсказками на полке кода и в Watch.

desktopSymbolSearch = false; // Focused finder / поиск с клавиатурным фокусом.


// EN: Filter qualified labels, putting prefix matches before substring matches.
// RU: Фильтровать полные имена, показывая совпадения начала раньше остальных.
desktopSymbolMatches = function(entries, query) {
    var needle = query.toLowerCase();
    var prefix = [];
    var partial = [];
    var at = 0;
    while (at < entries.length && prefix.length < 24) {
        var entry = entries[at];
        var offset = entry[0].toLowerCase().indexOf(needle);
        if (offset == 0) {
            var added = prefix.push(entry);
        } else {
            var alternate = entry[2];
            if (partial.length < 24 && (offset > 0 || (alternate && alternate.toLowerCase().indexOf(needle) >= 0))) {
                var added = partial.push(entry);
            }
        }
        at = at + 1;
    }
    return prefix.concat(partial).slice(0, 24);
};


// EN: Allocate editable search state with owner-local repaint and selection handlers.
// RU: Создать состояние поиска с локальными обработчиками выбора и перерисовки.
makeDesktopSymbolSearch = function(owner, entries, refresh, choose) {
    var search = [];
    search.owner = owner;
    search.entries = entries;
    search.refresh = refresh;
    search.choose = choose;
    search.query = "";
    search.open = false;
    search.at = 0;
    search.top = 0;
    return search;
};


// EN: Paint the collapsible field and up to four suggestions inside the given extent.
// RU: Нарисовать сворачиваемое поле и до четырёх подсказок в отведённом месте.
paintDesktopSymbolSearch = function(search, parent, depth, width, y, height, caption, compact) {
    var clip = parent.createEmptyMovieClip("symbolFinder", depth);
    clip._y = y;
    clip._hitWidth = width;
    clip._hitHeight = 21;
    search.clip = clip;
    clip.search = search;
    var label = "+ " + caption;
    if (search.open) {
        label = "− " + caption;
    }
    if (!compact) {
        search.icon = false;
        var toggle = _root.paintDesktopSVGSceneButton(clip, 1, label, [0, 0, width - 2, 20], !!search.open);
    } else {
        clip._hitHeight = 0;
    }
    if (search.open) {
        var fill = _root.paintDesktopSVGRect(clip, 0, 21, width - 2, 21, 16316658);
        var field = _root.desktopCodeText(clip, "query", 2, 5, 23, width - 10, 17, 2110501);
        field.text = search.query || "Type a name";
        field.hscroll = field.maxhscroll;
        if (desktopSymbolSearch == search && search.query) {
            var end = field.getScalarCount();
            var caret = field.setSelectionPreview(end, end, 13426431, 2315690);
        }
        clip._hitHeight = 43;
        search.rows = _root.desktopSymbolMatches(search.entries, search.query);
        var page = Math.max(0, Math.min(4, Math.floor((height - 43) / 18)));
        if (desktopSymbolSearch == search && page) {
            search.at = Math.max(0, Math.min(search.at, search.rows.length - 1));
            search.top = Math.max(0, Math.min(search.at, search.top), search.at - page + 1);
            var row = 0;
            while (row < page && search.top + row < search.rows.length) {
                var index = search.top + row;
                var option = _root.paintDesktopSVGSceneButton(clip, row + 3, search.rows[index][0],
                    [0, 43 + row * 18, width - 2, 17], search.at == index);
                row = row + 1;
            }
            clip._hitHeight = clip._hitHeight + row * 18;
        }
    }
    return Math.max(0, clip._hitHeight - 21 * !!compact);
};


// EN: Paint one shared magnifier without adding a collapsed search row.
// RU: Нарисовать общую лупу без отдельной свёрнутой строки поиска.
paintDesktopSearchIcon = function(search, parent, depth, x, y) {
    var icon = parent.createEmptyMovieClip("finderIcon", depth);
    icon._x = x;
    icon._y = y;
    icon._hitWidth = 17;
    icon._hitHeight = 20;
    var stroke = 3426660;
    if (search.open) {
        stroke = 1532599;
    }
    var outline = icon.lineStyle(1.5, stroke, 100);
    var started = icon.moveTo(12, 8);
    var lens = icon.curveTo(12, 4, 8, 4);
    var lens = icon.curveTo(4, 4, 4, 8);
    var lens = icon.curveTo(4, 12, 8, 12);
    var lens = icon.curveTo(12, 12, 12, 8);
    var moved = icon.moveTo(11, 11);
    var handle = icon.lineTo(15, 15);
    search.icon = icon;
};
