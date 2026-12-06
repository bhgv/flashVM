// Copyright (c) 2026 bhgv
// EN: Drive the paired debugger against a real held DisVM frame and sample RPC.
// RU: Проверить парный отладчик на живом кадре DisVM и снять показатели RPC.

watchTestTerminal = _root.onTerminalEvent; // Original terminal credit handler / штатная обработка кредитов.
watchTestPhase = 0; // Ordered attach, pause, diagnostics and resume / порядок действий.
watchTestRpc = false; // Both published transport roles appeared / видны оба участника.


// EN: Verify the opened record branch and the selected cycle's adjacency view.
// RU: Проверить раскрытую ветку и список связей выбранного цикла.
watchTestCycle = function(watch, pane) {
    var edges = watch.parents.f0;
    var at = 0;
    var link = false;
    while (Math.max(0, edges.length - at)) {
        var field = edges[at];
        if (!field[2].indexOf("record")) {
            link = field;
        }
        at = at + 1;
    }
    var valid = false;
    if (!!link * !!pane.watch) {
        watch.open["f0/" + link[5]] = true;
        watch.focus = link[1];
        var tree = _root.paintDesktopWatch();
        var rows = watch.rows;
        var cycle = false;
        var at = 0;
        while (Math.max(0, rows.length - at)) {
            cycle = cycle + rows[at][5];
            at = at + 1;
        }
        watch.mode = 1;
        var shown = _root.paintDesktopWatch();
        valid = cycle * !!watch.rows.length;
    }
    return valid;
};


// EN: Record both real diagnostic blocks as their pane is published.
// RU: Отметить обе реальные секции показателей при публикации панели.
function onDesktopRecord() {
    var kind = desktopWire.substr(21, 8);
    if (!kind.indexOf("00010022")) {
        var caption = desktopWire.substr(125);
        if (!caption.indexOf("Debug: StyxRPC\n")) {
            watchTestRpc = (caption.indexOf("C SDK transport\nTurns ") + 1) *
                (caption.indexOf("Peer named registry\nNames ") + 1);
        }
    }
}


// EN: Send the same toolbar actions as the paired menu, using committed tickets.
// RU: Передать действия парного меню с билетами опубликованной сцены.
onTerminalEvent = function() {
    var delay = _root.watchTestTerminal();
    if (desktopReady * !desktopOutgoing * !desktopOpen * !desktopSceneEnded) {
        var step = watchTestPhase;
        var watch = desktopWatch;
        var pane = _root.desktopRootWindow(watch.slot);
        if (!step) {
            watchTestPhase = 1;
            var attached = desktopChromeCommands.push([1, 38, ""]);
        }
        if (!(step - 1) * !!pane) {
            watchTestPhase = 2;
            var paused = desktopChromeCommands.push([1, 39, ""]);
        }
        if (!(step - 2) * !!watch.ready) {
            if (_root.watchTestCycle(watch, pane)) {
                watchTestPhase = 3;
                var inspected = desktopChromeCommands.push([1, 51, ""]);
            }
        }
        if (!(step - 3) * watchTestRpc) {
            watchTestPhase = 4;
            var resumed = desktopChromeCommands.push([1, 40, ""]);
        }
        if (!(step - 4) * !watch.ready * !!pane * !pane.getInstanceAtDepth(19)) {
            var logged = trace("PASS paired Watch drew a Dis cycle, sampled both RPC owners and cleared on resume");
            watchTestPhase = 5;
            desktopOutgoing = "fvd1:000000010000000100010003000000000000000000000000";
        }
    }
    return delay + (25 - delay) * !!Math.max(0, 0 - delay);
};
