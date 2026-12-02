// Copyright (c) 2026 bhgv
// EN: Present the shelf and popups from copied ActionScript layout.
// RU: Показывать полку и меню по скопированной раскладке ActionScript.

function showDesktopMenu(open, body, offset) {
    var rail = desktopFront.getInstanceAtDepth(4);
    var menu = desktopFront.getInstanceAtDepth(desktopPaletteLayerDepth);
    var at = 1;
    var top = rail.item60._y;
    while (Math.max(0, 12 - at)) {
        var buttonY = 56 + (at - 1) * 32 - offset;
        var buttonClip = rail["localButton" + at];
        var selected = !(at - open) + !(at - 6) * !(!desktopHelpShown);
        var prior = 0 - 1;
        if (buttonClip) {
            prior = buttonClip._desktopSelected;
        }
        if (prior - selected) {
            buttonClip = _root.drawDesktopChromeItem(rail, 220 + at, desktopMenuIds[at],
                [10, buttonY, 44, 27], 1, desktopMenuNames[at], selected);
            buttonClip._desktopSelected = selected;
            rail["localButton" + at] = buttonClip;
        }
        buttonClip._y = buttonY;
        buttonClip._visible = !(Math.max(48, buttonY) - buttonY) * !(Math.min(top, buttonY + 27) - buttonY - 27);
        at = at + 1;
    }
    if (open * body.length) {
        var opened = _root.showDesktopPopup(menu, open, body);
    } else {
        if (menu.localMenu) {
            menu.localMenu._visible = false;
        }
    }
}
