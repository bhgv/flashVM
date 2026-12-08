// Copyright (c) 2026 bhgv
// EN: Follow stopped object references and reveal their cards on the data canvas.
// RU: Переходить по ссылкам снимка и показывать карточки объектов на холсте.


// EN: Return the distance to one horizontal segment in canvas pixels.
// RU: Вернуть расстояние до горизонтального отрезка в пикселях холста.
desktopWatchDisplayLineDistance = function(x, y, start, end, height) {
    var along = Math.max(0, Math.min(start, end) - x, x - Math.max(start, end));
    return along + Math.abs(y - height);
};


// EN: Choose the nearest drawn connector in the visible gap between cards.
// RU: Выбрать ближайший соединитель в видимом промежутке между карточками.
desktopWatchDisplayEdgeAt = function(watch, viewport, x, y) {
    var world = viewport.world;
    var point = _root.desktopCodeLocal(world, x, y);
    var edges = watch.displayEdges;
    var best = false;
    var distance = 6 / (watch.displayScale || 1);
    var at = edges.length - 1;
    while (at >= 0) {
        var edge = edges[at];
        var line = edge[3];
        var start = _root.desktopWatchDisplayLineDistance(point.x, point.y, line[0], line[2], line[1]);
        var turn = _root.desktopWatchDisplayLineDistance(point.y, point.x, line[1], line[4], line[2]);
        var end = _root.desktopWatchDisplayLineDistance(point.x, point.y, line[2], line[3], line[4]);
        var closest = Math.min(start, turn, end);
        if (closest < distance) {
            best = edge;
            distance = closest;
        }
        at = at - 1;
    }
    return best;
};


// EN: Keep an already visible card in place and bring a clipped title back into view.
// RU: Оставить видимую карточку на месте или вернуть в окно обрезанный заголовок.
revealDesktopWatchDisplay = function(watch, viewport, pin) {
    var position = pin.position;
    if (viewport && position) {
        var scale = watch.displayScale || 1;
        var x = (watch.displayX || 0) + position[0] * scale;
        var y = (watch.displayY || 0) + position[1] * scale;
        var width = viewport._hitWidth;
        var height = viewport._hitHeight;
        var visible = Math.min(desktopWatchDisplayWidth * scale, Math.max(1, width - 18));
        if (x < 4 || x + visible > width - 4) {
            watch.displayX = Math.max(4, Math.floor((width - visible) / 2)) - position[0] * scale;
        }
        if (y < 4 || y + desktopWatchDisplayTitle * scale > height - 4) {
            watch.displayY = Math.max(4, Math.min(20, Math.floor(height / 6))) - position[1] * scale;
        }
    }
};


// EN: Select the original pin and reveal it without touching its canvas coordinates.
// RU: Выбрать исходное закрепление и показать его без изменения координат карточки.
followDesktopWatchDisplay = function(watch, viewport, target) {
    var pin = target[0];
    watch.selectedDisplay = pin;
    watch.selected = pin[0];
    var shown = _root.revealDesktopWatchDisplay(watch, viewport, pin);
};


// EN: Resolve an exact expression first, then an already displayed alias from this stop.
// RU: Найти сначала точное выражение, затем показанный псевдоним текущей остановки.
desktopWatchReferenceDisplay = function(watch, row) {
    var cards = watch.displayReferences[row[0][1]];
    return _root.desktopWatchDisplayTarget(false, row, cards);
};
