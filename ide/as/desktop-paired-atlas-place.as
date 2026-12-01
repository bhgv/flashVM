// Copyright (c) 2026 bhgv
// EN: Project a locally placed root onto its retained overview card.
// RU: Спроецировать локальное положение корня на сохранённую карточку карты.


// EN: Clip the root to the table extent and move/scale the existing card.
// RU: Обрезать корень по границам стола и преобразовать имеющуюся карточку.
function placeDesktopAtlasCard(card, pane, map) {
    var width = desktopFrontWidth - 144;
    var height = 7 * (desktopFrontHeight - 48);
    var x = pane._x - 84;
    var y = pane._y - 48;
    var right = Math.min(width, x + pane._hitWidth * pane._xscale / 100);
    var bottom = Math.min(height, y + pane._hitHeight * pane._yscale / 100);
    x = Math.max(0, x);
    y = Math.max(0, y);
    var visible = pane._visible * Math.max(0, right - x) * Math.max(0, bottom - y);
    card._visible = !(!visible);
    if (card._visible) {
        var sx = (map._hitWidth - 4) / width;
        var sy = (map._hitHeight - 4) / height;
        card._x = map._x + 2 + Math.floor(x * sx);
        card._y = map._y + 2 + Math.floor(y * sy);
        card._xscale = 100 * Math.max(1, Math.floor((right - x) * sx)) / card._hitWidth;
        card._yscale = 100 * Math.max(1, Math.floor((bottom - y) * sy)) / card._hitHeight;
    }
}
