// Copyright (c) 2026 bhgv
// EN: Keep persistent display positions and project one stopped snapshot onto the data canvas.
// RU: Хранить позиции карточек и раскладывать на холсте один снимок остановки.

desktopWatchDisplayTitle = 23;
desktopWatchDisplayLine = 18;
desktopWatchDisplayPage = 10; // Copied child rows visible inside one movable card.


// EN: Resolve one saved expression in its original scope and expand its copied children.
// RU: Найти сохранённое выражение в его области и раскрыть скопированные поля.
desktopWatchDisplayRows = function(watch, pin) {
    var path = pin[0];
    var entry = watch.paths[path];
    var field = ["", "-", "Unavailable", pin[1], ""];
    var removed = watch.removed[path];
    var historical = false;
    if (entry && entry[2] == pin[2]) {
        field = entry[0];
    } else {
        if (removed && removed[2] == pin[2]) {
            field = removed[0];
            historical = true;
        } else {
            if (_root.desktopWatchFieldOmitted(watch, path, pin[2])) {
                field[2] = "Not captured";
            }
        }
    }
    var branch = !historical && (watch.parents[field[1]] || watch.removedChildren[path]);
    var rows = [[field, path, 0, branch, branch && !pin.folded, false]];
    rows[0][9] = pin;
    rows[0].removed = historical;
    if (branch && !pin.folded) {
        watch.visits = 0;
        var children = _root.desktopWatchChildren(watch, rows, field[1], path, "|" + field[1] + "|", 1);
    }
    return rows;
};


// EN: Fit the title and visible field columns using the editor's monospace font.
// RU: Подогнать ширину под заголовок и видимые колонки моноширинного текста.
desktopWatchCardWidth = function(watch, pin, rows, available) {
    var width = Math.max(92, pin[1].length * 7 + 31);
    var at = 0;
    while (at < rows.length) {
        var row = rows[at];
        var value = _root.desktopWatchRowValue(watch, row);
        if (at) {
            var label = row[0][3].length * 7 + Math.min(row[2], 5) * 8 + 9;
            if (row[3]) {
                label = label + 14;
            }
            width = Math.max(width, Math.ceil(label / 0.44) + 4,
                Math.ceil((value.length * 7 + 15) / 0.56) + 4);
        } else {
            width = Math.max(width, value.length * 7 + 18);
        }
        at = at + 1;
    }
    return Math.min(width, Math.max(92, available - 24), 460);
};


// EN: Allocate positions for new displays and index every current object card.
// RU: Выделить позиции новым карточкам и индексировать карточки объектов.
layoutDesktopWatchDisplays = function(watch, wide) {
    var cards = [];
    var references = [];
    var columnWidth = 0;
    var at = 0;
    while (at < watch.pinned.length) {
        var pin = watch.pinned[at];
        var rows = _root.desktopWatchDisplayRows(watch, pin);
        pin.displayWidth = _root.desktopWatchCardWidth(watch, pin, rows, wide);
        columnWidth = Math.max(columnWidth, pin.displayWidth);
        var height = desktopWatchDisplayTitle + rows.length * desktopWatchDisplayLine + 5;
        var count = rows.length - 1;
        if (count > desktopWatchDisplayPage) {
            var limit = Math.floor((count - 1) / desktopWatchDisplayPage);
            pin.fieldPage = Math.max(0, Math.min(pin.fieldPage | 0, limit));
            var first = 1 + pin.fieldPage * desktopWatchDisplayPage;
            rows = [rows[0]].concat(rows.slice(first, first + desktopWatchDisplayPage));
            height = desktopWatchDisplayTitle + (rows.length + 1) * desktopWatchDisplayLine + 5;
        } else {
            if (count) {
                pin.fieldPage = 0;
            }
        }
        var card = [pin, rows, pin.displayWidth, height, count];
        var added = cards.push(card);
        var identity = rows[0][0][1];
        if (_root.desktopWatchIdentity(identity)) {
            if (!references[identity]) {
                references[identity] = [];
            }
            var alias = references[identity].push(card);
        }
        at = at + 1;
    }
    var columns = Math.max(1, Math.floor(wide / (columnWidth + 26)));
    var bottoms = [];
    var at = 0;
    while (at < cards.length) {
        var card = cards[at];
        var pin = card[0];
        var column = at % columns;
        var top = bottoms[column] || 12;
        if (!pin.position) {
            pin.position = [12 + column * (columnWidth + 26), top];
        }
        bottoms[column] = Math.max(top, pin.position[1] + card[3] + 22);
        at = at + 1;
    }
    watch.displayCards = cards;
    watch.displayReferences = references;
};


// EN: Draw the clipped canvas, independent displays and connections between displayed references.
// RU: Нарисовать ограниченный холст, отдельные карточки и связи показанных ссылок.
paintDesktopWatchDisplays = function(watch, canvas, wide, height) {
    var bar = canvas.createEmptyMovieClip("displayBar", 4);
    var arranged = _root.paintDesktopSVGSceneButton(bar, 1, "Arrange", [2, 23, 65, 19], false);
    var shrunk = _root.paintDesktopSVGSceneButton(bar, 2, "−", [68, 23, 23, 19], false);
    var enlarged = _root.paintDesktopSVGSceneButton(bar, 3, "+", [92, 23, 23, 19], false);
    var fitted = _root.paintDesktopSVGSceneButton(bar, 4, "Fit", [116, 23, 42, 19], false);
    var searchHeight = _root.paintDesktopWatchDisplaySearch(watch, canvas, bar, wide, height);
    var viewport = canvas.createEmptyMovieClip("displayViewport", 5);
    viewport._y = 45 + searchHeight;
    viewport._hitWidth = wide;
    viewport._hitHeight = Math.max(1, height - 64 - searchHeight);
    var grid = _root.paintDesktopWatchGrid(viewport);
    var world = viewport.createEmptyMovieClip("world", 1);
    var mask = viewport.createEmptyMovieClip("clip", 2);
    var filled = _root.paintDesktopSVGRect(mask, 0, 0, wide, viewport._hitHeight, 0);
    var clipped = world.setMask(mask);
    var layout = _root.layoutDesktopWatchDisplays(watch, wide);
    if (watch.displayReveal) {
        var shown = _root.revealDesktopWatchDisplay(watch, viewport, watch.displayReveal);
        watch.displayReveal = false;
    }
    world._xscale = (watch.displayScale || 1) * 100;
    world._yscale = world._xscale;
    world._x = watch.displayX || 0;
    world._y = watch.displayY || 0;
    var links = world.createEmptyMovieClip("links", 1);
    var connected = _root.paintDesktopWatchDisplayLinks(watch, links);
    var cards = world.createEmptyMovieClip("cards", 2);
    var positions = watch.displayCards;
    var at = 0;
    var selected = false;
    while (at < positions.length) {
        var display = positions[at];
        var drawn = _root.paintDesktopWatchDisplay(watch, cards, display, at);
        if (display[0] == watch.selectedDisplay) {
            selected = cards.getInstanceAtDepth(at + 1);
        }
        at = at + 1;
    }
    if (selected) {
        var raised = selected.swapDepths(cards.getNextHighestDepth());
    }
    if (!positions.length) {
        var label = _root.desktopCodeText(viewport, "empty", 3, 10, 7, wide - 20, 20, 5328731);
        label.text = "Use + or Watch this field in Locals to add a display";
    }
};
