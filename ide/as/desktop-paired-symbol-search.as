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
            if (offset > 0 && partial.length < 24) {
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
paintDesktopSymbolSearch = function(search, parent, depth, width, y, height, caption) {
    var clip = parent.createEmptyMovieClip("symbolFinder", depth);
    clip._y = y;
    clip._hitWidth = width;
    clip._hitHeight = 21;
    search.clip = clip;
    var label = "+ " + caption;
    if (search.open) {
        label = "− " + caption;
    }
    var toggle = _root.paintDesktopSVGSceneButton(clip, 1, label, [0, 0, width - 2, 20], !!search.open);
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
    return clip._hitHeight;
};


// EN: Commit only an existing suggestion and release keyboard input to the owner.
// RU: Принять существующую подсказку и вернуть ввод окну-владельцу.
chooseDesktopSymbolSearch = function(search, index) {
    var choice = search.rows[index];
    if (choice) {
        desktopSymbolSearch = false;
        var chosen = search.choose(search.owner, choice[1]);
        var drawn = search.refresh(search.owner);
    }
};


// EN: Route a primary press inside the finder. Return whether it owns that press.
// RU: Обработать нажатие основной кнопкой в поиске и вернуть признак обработки.
pressDesktopSymbolSearch = function(search, x, y) {
    var clip = search.clip;
    var handled = false;
    if (clip) {
        var point = _root.desktopCodeLocal(clip, x, y);
        if (point.x >= 0 && point.x < clip._hitWidth && point.y >= 0 && point.y < clip._hitHeight) {
            handled = true;
            if (point.y < 21) {
                search.open = !search.open;
                desktopSymbolSearch = false;
                if (search.open) {
                    desktopSymbolSearch = search;
                }
                var drawn = search.refresh(search.owner);
            } else {
                if (point.y < 43) {
                    desktopSymbolSearch = search;
                    var drawn = search.refresh(search.owner);
                } else {
                    var chosen = _root.chooseDesktopSymbolSearch(search, search.top + Math.floor((point.y - 43) / 18));
                }
            }
        }
    }
    return handled;
};


// EN: Accept native text and suggestion keys only while the finder owns focus.
// RU: Принимать текст и клавиши подсказок только при фокусе поиска.
handleDesktopSymbolSearchKey = function(kind, code, phase, text, control) {
    var search = desktopSymbolSearch;
    var handled = !!search && !search.owner.closed && !search.owner.window.closed;
    if (!handled) {
        desktopSymbolSearch = false;
    } else {
        if (kind == 4 && text) {
            var query = (search.query + text).split("\n").join(" ");
            search.query = query.substr(0, query.scalarOffset(Math.min(128, query.scalarCount(0, query.length))));
            search.at = 0;
            search.top = 0;
            var drawn = search.refresh(search.owner);
        }
        if (kind == 1 && phase) {
            if (code == 13) {
                var chosen = _root.chooseDesktopSymbolSearch(search, search.at);
            } else {
                if (code == 27) {
                    desktopSymbolSearch = false;
                }
                if (code == 8) {
                    var last = search.query.scalarCount(0, search.query.length) - 1;
                    search.query = search.query.substr(0, search.query.scalarOffset(Math.max(0, last)));
                    search.at = 0;
                    search.top = 0;
                }
                if (code == 65 && control) {
                    search.query = "";
                    search.at = 0;
                    search.top = 0;
                }
                if (code == 38) {
                    search.at = Math.max(0, search.at - 1);
                }
                if (code == 40) {
                    search.at = Math.min(search.rows.length - 1, search.at + 1);
                }
                var drawn = search.refresh(search.owner);
            }
        }
    }
    return handled;
};



// EN: Release the search when the user presses outside its visible controls.
// RU: Снять фокус поиска при нажатии за пределами его видимых элементов.
unfocusDesktopSymbolSearchAt = function(x, y) {
    var search = desktopSymbolSearch;
    if (search && search.clip) {
        var clip = search.clip;
        var point = _root.desktopCodeLocal(clip, x, y);
        if (point.x < 0 || point.x >= clip._hitWidth || point.y < 0 || point.y >= clip._hitHeight) {
            desktopSymbolSearch = false;
            var drawn = search.refresh(search.owner);
        }
    }
};
