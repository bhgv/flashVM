// Copyright (c) 2026 bhgv
// EN: Present the shelf and popups from copied ActionScript layout.
// RU: Показывать полку и меню по скопированной раскладке ActionScript.

function showDesktopShelf(offset) {
    var shelf = desktopFront.getInstanceAtDepth(3);
    var slot = 1;
    while (Math.max(0, 9 - slot)) {
        var card = shelf["item" + (slot + 19)];
        if (card) {
            var top = card._desktopShelfY - offset;
            card._y = top;
            card._visible = !(!Math.max(0, desktopFrontHeight - top) *
                Math.max(0, top + card._hitHeight - 72));
        }
        slot = slot + 1;
    }
}
