// Copyright (c) 2026 bhgv
// EN: Keep the Watch canvas camera separate from the desktop camera and card positions.
// RU: Хранить камеру холста Watch отдельно от камеры стола и координат карточек.


// EN: Apply a toolbar command to this Watch, fitting the complete graph if requested.
// RU: Выполнить команду этого Watch, при необходимости вместив граф целиком.
commandDesktopWatchDisplay = function(watch, viewport, command) {
    if (command == 1) {
        var at = 0;
        while (at < watch.pinned.length) {
            watch.pinned[at].position = false;
            at = at + 1;
        }
        watch.displayX = 0;
        watch.displayY = 0;
        watch.displayScale = 1;
        watch.displayReveal = false;
    } else {
        if (command == 4) {
            var fitted = _root.fitDesktopWatchDisplays(watch, viewport);
        } else {
            var factor = 1.25;
            if (command == 2) {
                factor = 0.8;
            }
            var zoomed = _root.zoomDesktopWatchDisplays(watch, viewport, factor);
        }
    }
};


// EN: Scale around the viewport center while retaining the same graph point there.
// RU: Масштабировать вокруг центра окна, оставляя там прежнюю точку графа.
zoomDesktopWatchDisplays = function(watch, viewport, factor) {
    var before = watch.displayScale || 1;
    var after = Math.max(0.025, Math.min(3, before * factor));
    var ratio = after / before;
    var x = viewport._hitWidth / 2;
    var y = viewport._hitHeight / 2;
    watch.displayScale = after;
    watch.displayX = x + ((watch.displayX || 0) - x) * ratio;
    watch.displayY = y + ((watch.displayY || 0) - y) * ratio;
};


// EN: Fit the bounds of all cards and paths, leaving their individual positions untouched.
// RU: Вписать все карточки и линии, сохранив их индивидуальные координаты.
fitDesktopWatchDisplays = function(watch, viewport) {
    var cards = watch.displayCards;
    var first = cards[0];
    if (first) {
        var left = first[0].position[0];
        var top = first[0].position[1];
        var right = left + first[2];
        var bottom = top + first[3];
        var at = 1;
        while (at < cards.length) {
            var card = cards[at];
            var position = card[0].position;
            left = Math.min(left, position[0]);
            top = Math.min(top, position[1]);
            right = Math.max(right, position[0] + card[2]);
            bottom = Math.max(bottom, position[1] + card[3]);
            at = at + 1;
        }
        var edges = watch.displayEdges;
        var at = 0;
        while (at < edges.length) {
            var geometry = edges[at][3];
            right = Math.max(right, geometry[2], geometry[3] + 8);
            at = at + 1;
        }
        var width = viewport._hitWidth;
        var height = viewport._hitHeight;
        var scale = Math.min(1, Math.max(1, width - 18) / (right - left),
            Math.max(1, height - 18) / (bottom - top));
        watch.displayScale = scale;
        watch.displayX = (width - (right + left) * scale) / 2;
        watch.displayY = (height - (bottom + top) * scale) / 2;
    }
};
