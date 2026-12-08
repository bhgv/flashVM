// Copyright (c) 2026 bhgv
// EN: Check multiple Watch displays on the real stopped movie.
// RU: Проверить несколько карточек Watch на остановленном ролике.


// EN: Page the retained fields and distinguish an omitted path in a partial copy.
// RU: Листать полученные поля и отличать пропуск в неполном снимке.
pairedMovieWatchPages = function() {
    var watch = [];
    var path = "f0/6e";
    var scope = "fixture";
    var pin = [path, "node", scope];
    watch.pinned = [pin];
    watch.paths = [];
    watch.paths[path] = [["f0", "o1", "object", "node", "", "6e"], "node", scope];
    watch.parents = [];
    watch.parents.o1 = [];
    watch.partial = true;
    var at = 0;
    while (at < 17) {
        var row = watch.parents.o1.push(["o1", "-", "number", "field" + at, "" + at, "k" + at]);
        at = at + 1;
    }
    var laid = _root.layoutDesktopWatchDisplays(watch, 400);
    var first = watch.displayCards[0];
    pin.fieldPage = 1;
    var laid = _root.layoutDesktopWatchDisplays(watch, 400);
    var second = watch.displayCards[0];
    var missing = _root.desktopWatchDisplayRows(watch, [path + "/6d", "node.missing", scope]);
    if (first[1].length == 11 && second[1].length == 8 && second[1][1][0][3] == "field10" &&
        first[0].position == second[0].position && missing[0][0][2] == "Not captured") {
        trace("PASS Watch pages its copied fields and identifies an incomplete value");
    }
};


// EN: Open aliases and an independent field, then move one card by its title.
// RU: Открыть псевдонимы и отдельное поле, затем перенести карточку за заголовок.
pairedMovieWatchDisplays = function(watch, draft) {
    var payload = _root.desktopDebugWordPath(watch, ["payload", "", 0]);
    var alias = _root.desktopDebugWordPath(watch, ["alias", "", 0]);
    var field = watch.scopeTestPath;
    var passed = false;
    if (payload && alias && field) {
        var kept = _root.toggleDesktopWatchPin(watch, payload);
        var kept = _root.toggleDesktopWatchPin(watch, alias);
        var pane = watch.window.pane;
        var painted = _root.paintDesktopWatchPane(watch, pane, pane.details, []);
        var cards = watch.displayCards;
        var payloadCard = cards[cards.length - 2];
        var aliasCard = cards[cards.length - 1];
        var identity = payloadCard[1][0][0][1];
        var links = watch.displayReferences[identity];
        var target = _root.desktopWatchDisplayTarget(payloadCard, payloadCard[1][0], links);
        var pin = payloadCard[0];
        watch.displayX = 0;
        watch.displayY = 0;
        // EN/RU: Keep the connector visible before the hit / оставить стрелку видимой перед кликом.
        var gap = 48;
        var wide = pane.watch.displayViewport._hitWidth;
        var start = wide - payloadCard[2] - gap - 4;
        pin.position = [start, 12];
        aliasCard[0].position = [start + payloadCard[2] + gap, 12];
        var painted = _root.paintDesktopWatchPane(watch, pane, pane.details, []);
        var point = [];
        point.x = pin.position[0] + 20;
        point.y = pin.position[1] + 6;
        var global = pane.watch.displayViewport.localToGlobal(point);
        var clicked = _root.pressDesktopWatchDisplay(watch, pane, point.x, point.y);
        var moved = _root.continueDesktopWatchDisplay(2, 1, 3, point.x + 19, point.y + 13);
        passed = cards.length >= 3 && target == aliasCard && clicked && moved &&
            pin.position[0] == start + 19 && pin.position[1] == 25 &&
            aliasCard[0].position[0] == start + payloadCard[2] + gap &&
            !!pane.watch.displayViewport.world.links;
        if (passed) {
            var paged = _root.pairedMovieWatchPages();
            var navigation = _root.pairedMovieFollowWatchDisplay(watch, pane, pin, aliasCard[0]);
            if (navigation) {
                trace("PASS Watch followed a connector, displayed its value tip and fitted all cards");
            }
            var before = [];
            before.x = 0;
            before.y = 0;
            var mapped = draft.pane.localToGlobal(before);
            var pan = desktopLocalPan;
            var scroll = desktopLocalScroll;
            var camera = _root.showDesktopTable(pan + 32, scroll + 17);
            var after = [];
            after.x = 0;
            after.y = 0;
            var mapped = draft.pane.localToGlobal(after);
            passed = Math.abs(after.x - before.x - 32) < 1 && Math.abs(after.y - before.y + 17) < 1;
            var restored = _root.showDesktopTable(pan, scroll);
        }
        watch.mode = 0;
        var painted = _root.paintDesktopWatchPane(watch, pane, pane.details, []);
    }
    return passed;
};
