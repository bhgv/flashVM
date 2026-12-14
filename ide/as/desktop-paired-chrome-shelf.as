// Copyright (c) 2026 bhgv
// EN: Present the shelf and popups from copied ActionScript layout.
// RU: Показывать полку и меню по скопированной раскладке ActionScript.

function showDesktopShelf(offset) {
    var shelf = desktopFront.getInstanceAtDepth(3);
    var span = shelf.debugSpan | 0;
    var extra = shelf.debugWindows.entries;
    var at = 0;
    while (at < extra.length) {
        var card = extra[at][0];
        var top = 8 + at * desktopDebugCardStep - offset;
        card._y = top;
        card._visible = top >= 8 && top + desktopDebugCardHeight <= desktopFrontHeight;
        at = at + 1;
    }
    var slot = 1;
    while (Math.max(0, 9 - slot)) {
        var card = shelf["item" + (slot + 19)];
        if (card) {
            var top = card._desktopShelfY + span - offset;
            card._y = top;
            card._visible = !(!Math.max(0, desktopFrontHeight - top) *
                Math.max(0, top + card._hitHeight - 8));
        }
        slot = slot + 1;
    }
}


// EN: Return the scrolling bottom edge of the combined debugger and document shelf.
// RU: Вернуть нижнюю границу прокрутки общей полки отладчика и документов.
desktopShelfBottom = function(shelf) {
    var bottom = 8;
    var slot = 1;
    while (slot <= 8) {
        var card = shelf["item" + (slot + 19)];
        if (card) {
            bottom = Math.max(bottom, card._desktopShelfY + card._hitHeight + 8);
        }
        slot = slot + 1;
    }
    return bottom + (shelf.debugSpan | 0);
};
