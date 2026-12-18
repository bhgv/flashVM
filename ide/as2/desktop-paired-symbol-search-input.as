// Copyright (c) 2026 bhgv
// EN: Route compact search, suggestions and keyboard focus.
// RU: Обрабатывать компактный поиск, подсказки и фокус клавиатуры.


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
    var icon = search.icon;
    if (icon) {
        var point = _root.desktopCodeLocal(icon, x, y);
        if (point.x >= 0 && point.x < 17 && point.y >= 0 && point.y < 20) {
            var toggled = _root.toggleDesktopSymbolSearch(search);
            handled = true;
        }
    }
    if (!handled && clip) {
        var point = _root.desktopCodeLocal(clip, x, y);
        if (point.x >= 0 && point.x < clip._hitWidth && point.y >= 0 && point.y < clip._hitHeight) {
            handled = true;
            if (point.y < 21) {
                var toggled = _root.toggleDesktopSymbolSearch(search);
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
        var iconPoint = _root.desktopCodeLocal(search.icon, x, y);
        var onIcon = search.icon && iconPoint.x >= 0 && iconPoint.x < 17 && iconPoint.y >= 0 && iconPoint.y < 20;
        if (!onIcon && (point.x < 0 || point.x >= clip._hitWidth || point.y < 0 || point.y >= clip._hitHeight)) {
            desktopSymbolSearch = false;
            var drawn = search.refresh(search.owner);
        }
    }
};


// EN: Change visibility and return focus to the correct owner.
// RU: Изменить видимость и передать фокус нужному владельцу.
toggleDesktopSymbolSearch = function(search) {
    search.open = !search.open;
    desktopSymbolSearch = false;
    if (search.open) {
        desktopSymbolSearch = search;
    }
    var drawn = search.refresh(search.owner);
};
