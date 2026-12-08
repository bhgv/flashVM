// Copyright (c) 2026 bhgv
// EN: Connect copied references and aliases between persistent Watch displays.
// RU: Связывать скопированные ссылки и псевдонимы устойчивых карточек Watch.


// EN: Link each visible reference to a displayed target, favoring its exact expression.
// RU: Связать каждую видимую ссылку с показанной целью, предпочитая точное выражение.
paintDesktopWatchDisplayLinks = function(watch, graph) {
    var cards = watch.displayCards;
    var edges = [];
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
                var geometry = _root.desktopWatchDisplayLinkGeometry(card, target, index);
                var edge = [card, row, target, geometry];
                var stored = edges.push(edge);
                var ink = 4426420;
                if (card[0] == watch.selectedDisplay && row[1] == watch.selected) {
                    ink = 34836;
                }
                var drawn = _root.paintDesktopWatchDisplayLink(graph, geometry, ink);
            }
            index = index + 1;
        }
        at = at + 1;
    }
    watch.displayEdges = edges;
};


// EN: Preserve alias identity and treat a back-reference in a field as a real loop.
// RU: Сохранять общую сущность псевдонимов, а обратную ссылку поля показывать петлёй.
desktopWatchDisplayTarget = function(card, row, targets) {
    var exact = false;
    var fallback = false;
    var index = 0;
    while (!exact && index < targets.length) {
        var target = targets[index];
        if (target != card && target[0] != row[9]) {
            if (!fallback) {
                fallback = target;
            }
            if (target[0][0] == row[1]) {
                exact = target;
            }
        }
        index = index + 1;
    }
    if (!exact && !fallback && card && targets.length && row != card[1][0]) {
        fallback = targets[0];
    }
    return exact || fallback;
};


// EN: Return the corners of a copied relationship in unscrolled canvas pixels.
// RU: Вернуть углы маршрута связи в пикселях холста без учёта прокрутки.
desktopWatchDisplayLinkGeometry = function(from, to, row) {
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
    return [left, start, middle, right, end, direction];
};


// EN: Draw the same path that the pointer handler uses, including its arrowhead.
// RU: Нарисовать линию, по которой определяется попадание указателя, со стрелкой.
paintDesktopWatchDisplayLink = function(graph, geometry, color) {
    var left = geometry[0];
    var start = geometry[1];
    var middle = geometry[2];
    var right = geometry[3];
    var end = geometry[4];
    var direction = geometry[5];
    var ink = graph.lineStyle(1, color, 100);
    var moved = graph.moveTo(left, start);
    var drawn = graph.lineTo(middle, start);
    var drawn = graph.lineTo(middle, end);
    var drawn = graph.lineTo(right + direction, end);
    var drawn = graph.lineTo(right - direction * 6, end - 4);
    var moved = graph.moveTo(right + direction, end);
    var drawn = graph.lineTo(right - direction * 6, end + 4);
};
