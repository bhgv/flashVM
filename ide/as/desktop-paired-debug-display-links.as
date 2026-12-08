// Copyright (c) 2026 bhgv
// EN: Connect copied references and aliases between persistent Watch displays.
// RU: Связывать скопированные ссылки и псевдонимы устойчивых карточек Watch.


// EN: Link each visible reference to a displayed target, favoring its exact expression.
// RU: Связать каждую видимую ссылку с показанной целью, предпочитая точное выражение.
paintDesktopWatchDisplayLinks = function(watch, graph) {
    var cards = watch.displayCards;
    var at = 0;
    while (at < cards.length) {
        var card = cards[at];
        var rows = card[1];
        var index = 0;
        while (index < rows.length) {
            var row = rows[index];
            var targets = watch.displayReferences[row[0][1]];
            var target = _root.desktopWatchDisplayTarget(card, row, targets);
            if (target) {
                var line = _root.paintDesktopWatchDisplayLink(graph, card, target, index);
            }
            index = index + 1;
        }
        at = at + 1;
    }
};


// EN: Preserve alias identity and treat a back-reference in a field as a real loop.
// RU: Сохранять общую сущность псевдонимов, а обратную ссылку поля показывать петлёй.
desktopWatchDisplayTarget = function(card, row, targets) {
    var exact = false;
    var fallback = false;
    var index = 0;
    while (!exact && index < targets.length) {
        var target = targets[index];
        if (target != card) {
            if (!fallback) {
                fallback = target;
            }
            if (target[0][0] == row[1]) {
                exact = target;
            }
        }
        index = index + 1;
    }
    if (!exact && !fallback && targets.length && row != card[1][0]) {
        fallback = targets[0];
    }
    return exact || fallback;
};


// EN: Route orthogonal arrows around their card, including a self-reference.
// RU: Вести прямоугольные стрелки вокруг карточки, включая ссылки на себя.
paintDesktopWatchDisplayLink = function(graph, from, to, row) {
    var source = from[0].position;
    var destination = to[0].position;
    var left = source[0] + from[2];
    var start = source[1] + desktopWatchDisplayTitle + row * desktopWatchDisplayLine + 9;
    var right = destination[0];
    var end = destination[1] + 11;
    var direction = 1;
    var middle = Math.max(left + 8, Math.floor((left + right) / 2));
    if (right < left + 10) {
        right = right + to[2];
        direction = 0 - 1;
        middle = Math.max(left, right) + 10 + row % 4 * 3;
    }
    var ink = graph.lineStyle(1, 4426420, 100);
    var moved = graph.moveTo(left, start);
    var drawn = graph.lineTo(middle, start);
    var drawn = graph.lineTo(middle, end);
    var drawn = graph.lineTo(right + direction, end);
    var drawn = graph.lineTo(right - direction * 6, end - 4);
    var moved = graph.moveTo(right + direction, end);
    var drawn = graph.lineTo(right - direction * 6, end + 4);
};
