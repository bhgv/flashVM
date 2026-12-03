// Copyright (c) 2026 bhgv
// EN: Exercise retained TextField scrolling and camera scrollbar input on the paired player.
// RU: Проверить прокрутку TextField и ввод полос камеры в парном плеере.


// EN: Replay local wheel, two-contact and thumb transitions without a Dis input exchange.
// RU: Воспроизвести колесо, два контакта и движение бегунка без обмена вводом с Dis.
function checkPairedScrollbars() {
    var nativeInput = hostInput;
    var activePane = desktopPointerPane;
    var fakeInput = [];
    fakeInput.get = function(name) {
        return 3 * !name.indexOf("wheel");
    };
    fakeInput.accept = function() {
        return true;
    };
    fakeInput.publishFrame = function() {
        return true;
    };
    hostInput = fakeInput;
    var pane = _root.createEmptyMovieClip("scrollFixture", 1999);
    var body = pane.createTextField("body", 2, 0, 0, 220, 84);
    var terminal = [];
    terminal.pane = pane;
    terminal.slot = 1;
    terminal.top = 1;
    terminal.follow = true;
    var text = "";
    var line = 0;
    while (Math.max(0, 40 - line)) {
        text = text + "row " + line + " with a wrapped line of terminal text\n";
        line = line + 1;
    }
    pane._desktopTerminal = terminal;
    desktopPointerPane = pane;
    var painted = _root.applyDesktopShellReply(terminal, [1, text, 0 - 1, 0 - 1, "", false]);
    var bottom = terminal.top;
    var wheel = _root.routeDesktopShellScroll(3, 0, 1, 40, 30);
    var afterWheel = terminal.top;
    var start = _root.routeDesktopShellScroll(8, 2, 1, 50, 20);
    var moved = _root.routeDesktopShellScroll(8, 2, 2, 50, 60);
    var ended = _root.routeDesktopShellScroll(8, 2, 3, 50, 60);
    var swiped = Math.max(0, afterWheel - terminal.top);
    var pressed = _root.routeDesktopShellScroll(2, 1, 2, 216, 1);
    var released = _root.routeDesktopShellScroll(2, 1, 3, 216, 1);
    var top = !(terminal.top - 1);
    var followed = _root.applyDesktopShellReply(terminal, [2, text + "new output\n", 0 - 1, 0 - 1, "", false]);
    var atEnd = !(terminal.top - pane.shellBody.text.maxscroll);
    var shellPass = !!(bottom - 1) * wheel * !!(bottom - afterWheel) * start * moved * ended *
        !!swiped * pressed * released * top * atEnd;

    var editor = [];
    editor.pane = pane;
    editor.paper = pane.createEmptyMovieClip("paperFixture", 8);
    editor.scale = 1 / 5;
    editor.frame = [0, "svg", [], [], [200, 500, 300]];
    editor.queue = [];
    pane._desktopVector = editor;
    var bars = _root.paintDesktopSVGScroll(editor);
    var across = _root.routeDesktopSVGScroll(2, 1, 2, 197, 125);
    var drag = _root.routeDesktopSVGScroll(2, 1, 1, 3, 125);
    var endAcross = _root.routeDesktopSVGScroll(2, 1, 3, 3, 125);
    var down = _root.routeDesktopSVGScroll(2, 1, 2, 205, 117);
    var endDown = _root.routeDesktopSVGScroll(2, 1, 3, 205, 117);
    var first = editor.queue[0][0];
    var last = editor.queue[1][0];
    var svgPass = across * drag * endAcross * down * endDown * !(editor.queue.length - 2) *
        !first[0].indexOf("camera") * !first[1] * !first[2] *
        !last[0].indexOf("camera") * last[1] * !(last[2] - 1);
    desktopPointerPane = activePane;
    hostInput = nativeInput;
    var retired = pane.removeMovieClip();
    return [shellPass, svgPass];
}
