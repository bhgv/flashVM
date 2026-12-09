// Copyright (c) 2026 bhgv
// EN: Keep the selected Watch expressions and their reveal requests.
// RU: Хранить выбранные выражения Watch и запросы показа их карточек.


// EN: Toggle one path in its original scope. A pin is a path, never a VM address.
// RU: Переключить путь в его области. Закрепление хранит путь, а не адрес VM.
toggleDesktopWatchPin = function(watch, path) {
    var index = _root.desktopWatchPinIndex(watch, path);
    if (index >= 0) {
        var removed = _root.removeDesktopWatchPin(watch, index);
    } else {
        var shown = _root.showDesktopWatchPin(watch, path);
    }
};


// EN: Find the exact path and scope. Missing current values can still be unpinned.
// RU: Найти точный путь и область. Закрепление можно снять и без текущего значения.
desktopWatchPinIndex = function(watch, path) {
    var current = watch.paths[path];
    var at = 0;
    var index = 0 - 1;
    while (index < 0 && at < watch.pinned.length) {
        var pin = watch.pinned[at];
        if (pin[0] == path && (!current || pin[2] == current[2])) {
            index = at;
        }
        at = at + 1;
    }
    return index;
};


// EN: Test whether a matching display already exists for a stopped value.
// RU: Проверить, есть ли карточка для значения текущей остановки.
desktopWatchIsPinned = function(watch, path) {
    return _root.desktopWatchPinIndex(watch, path) >= 0;
};


// EN: Open or reveal an existing pin without toggling it off.
// RU: Открыть или показать существующую карточку без снятия закрепления.
showDesktopWatchPin = function(watch, path) {
    var current = watch.paths[path];
    var index = _root.desktopWatchPinIndex(watch, path);
    var pin = watch.pinned[index];
    if (!pin && current && watch.pinned.length < 32) {
        pin = [path, current[1], current[2]];
        var added = watch.pinned.push(pin);
        watch.pinsVersion = (watch.pinsVersion || 0) + 1;
    }
    if (pin) {
        var shown = _root.selectDesktopWatchPin(watch, pin);
    }
    return !!pin;
};


// EN: Upgrade saved Dis cards keyed by a byte offset when exactly one sampled expression matches.
// RU: Обновить сохранённые карточки Dis со смещением при одном точном совпадении выражения.
rebindDesktopDisWatchPins = function(watch) {
    var index = 0;
    while (index < watch.pinned.length) {
        var pin = watch.pinned[index];
        var root = pin[0].split("/")[1];
        if (root.substr(0, 2) == "2b") {
            var found = "";
            var unique = true;
            var at = 0;
            while (unique && at < watch.pathOrder.length) {
                var path = watch.pathOrder[at];
                var value = watch.paths[path];
                if (value[1] == pin[1] && value[2] == pin[2]) {
                    unique = !found;
                    found = path;
                }
                at = at + 1;
            }
            if (unique && found && found != pin[0]) {
                var previous = pin[2] + "/" + pin[0];
                watch.formats[pin[2] + "/" + found] = watch.formats[previous];
                delete watch.formats[previous];
                if (watch.selectedDisplay == pin) {
                    watch.selected = found;
                }
                pin[0] = found;
                watch.pinsVersion = (watch.pinsVersion | 0) + 1;
            }
        }
        index = index + 1;
    }
};


// EN: Remove exactly one pin and clear any pending reveal of it.
// RU: Удалить одно закрепление и сбросить отложенный показ его карточки.
removeDesktopWatchPin = function(watch, index) {
    var pin = watch.pinned[index];
    if (pin) {
        if (watch.displayReveal == pin) {
            watch.displayReveal = false;
        }
        if (watch.selectedDisplay == pin) {
            watch.selectedDisplay = false;
        }
        var removed = watch.pinned.splice(index, 1);
        watch.pinsVersion = (watch.pinsVersion || 0) + 1;
    }
};


// EN: Select a particular pin, even if another frame has an expression with the same spelling.
// RU: Выбрать конкретное закрепление, даже если в другом кадре есть такое же имя.
selectDesktopWatchPin = function(watch, pin) {
    watch.displayReveal = pin;
    watch.selectedDisplay = pin;
    watch.selected = pin[0];
    watch.mode = 2;
    watch.top = 0;
};
