// Copyright (c) 2026 bhgv
// EN: Scroll a terminal's shaped text locally using the wheel, track or two fingers.
// RU: Прокручивать готовый текст терминала колесом, полосой или двумя пальцами.


// EN: Set the one-based top row on the retained field without a worker or Styx request.
// RU: Задать верхнюю строку готового поля без запроса потоку или Styx.
scrollDesktopShell = function(terminal, row) {
    var field = terminal.pane.shellBody.text;
    if (!!field * !terminal.closed) {
        var current = field.scroll;
        field.scroll = Math.max(1, Math.min(field.maxscroll, Math.round(row)));
        terminal.top = field.scroll;
        terminal.follow = !(terminal.top - field.maxscroll);
        terminal.atEnd = terminal.follow;
        if (terminal.top - current) {
            var painted = _root.paintDesktopShellBar(terminal);
            var shown = _root.presentDesktopShell(terminal);
        }
    }
};


// EN: Convert an offered stage position to a terminal overlay's local pixels.
// RU: Преобразовать предложенную позицию сцены в пиксели наложения терминала.
desktopShellScrollPoint = function(terminal, x, y) {
    var point = [];
    point.x = x;
    point.y = y;
    var placed = terminal.pane.shellBody.globalToLocal(point);
    return point;
};


// EN: Continue an admitted contact over other panes; closing the pane cancels it.
// RU: Продолжить захваченный контакт над другими окнами; закрытие отменяет его.
continueDesktopShellScroll = function(capture, kind, code, phase, x, y) {
    var touch = !(kind - 8);
    var matching = !(kind - capture[1]) * !(code - capture[2]);
    var up = !(phase - 3);
    var terminal = capture[0];
    if (terminal.closed + !terminal.pane.shellBody + touch * !(code - 6)) {
        desktopShellScrollCapture = false;
    } else {
        if (matching) {
            var point = _root.desktopShellScrollPoint(terminal, x, y);
            var field = terminal.pane.shellBody.text;
            if (capture[3]) {
                var fraction = _root.desktopScrollbarFraction(point.y, capture[4], terminal.scrollBar);
                var scrolled = _root.scrollDesktopShell(terminal, 1 + fraction * (field.maxscroll - 1));
            } else {
                var rowHeight = field._height / Math.max(1, terminal.pageRows);
                var scrolled = _root.scrollDesktopShell(terminal, capture[5] + (capture[4] - point.y) / rowHeight);
            }
            if (up) {
                desktopShellScrollCapture = false;
            }
        }
    }
    return matching;
};


// EN: Claim a wheel over the body, a thumb drag or the two-contact centroid.
// RU: Принять колесо над телом, перетаскивание бегунка или центр двух контактов.
routeDesktopShellScroll = function(kind, code, phase, x, y) {
    var capture = desktopShellScrollCapture;
    var handled = false;
    if (capture) {
        handled = _root.continueDesktopShellScroll(capture, kind, code, phase, x, y);
    }
    var terminal = desktopPointerPane._desktopTerminal;
    var field = terminal.pane.shellBody.text;
    if (!handled * !!field * !terminal.closed) {
        var point = _root.desktopShellScrollPoint(terminal, x, y);
        var width = field._width;
        var inside = !(Math.max(0, 0 - point.x) + Math.max(0, point.x - width - 10) +
            Math.max(0, 0 - point.y) + Math.max(0, point.y - field._height));
        if (inside) {
            if (!(kind - 3) * !hostInput.get("control")) {
                var wheel = hostInput.get("wheel");
                var steps = Math.max(1, Math.min(24, Math.round(Math.abs(wheel))));
                var moved = _root.scrollDesktopShell(terminal, terminal.top + steps * (2 * !!Math.max(0, 0 - wheel) - 1));
                handled = true;
            }
            var two = !(kind - 8) * !(code - 2) * !(phase - 1);
            var bar = !(kind - 2) * !(code - 1) * !(phase - 2) * !Math.max(0, width - point.x);
            if (two + bar) {
                var grab = point.y;
                if (bar) {
                    grab = _root.desktopScrollbarGrab(point.y, terminal.scrollBar);
                    var fraction = _root.desktopScrollbarFraction(point.y, grab, terminal.scrollBar);
                    var moved = _root.scrollDesktopShell(terminal, 1 + fraction * (field.maxscroll - 1));
                }
                desktopShellScrollCapture = [terminal, kind, code, bar, grab, terminal.top];
                handled = true;
            }
        }
    }
    if (handled) {
        handled = hostInput.accept();
    }
    return handled;
};
