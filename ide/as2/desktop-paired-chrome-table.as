// Copyright (c) 2026 bhgv
// EN: Present the shelf and popups from copied ActionScript layout.
// RU: Показывать полку и меню по скопированной раскладке ActionScript.

function showDesktopTable(pan, scroll) {
    var windows = desktopFront.windows;
    var scale = desktopFrontTableScale;
    desktopFrontTableX = 84 * (1 - scale) + pan;
    desktopFrontTableY = 0 - scroll;
    windows._x = desktopFrontTableX;
    windows._y = desktopFrontTableY;
    var rail = desktopFront.getInstanceAtDepth(4);
    var map = rail.item60;
    var width = desktopFrontWidth - 144;
    var height = desktopFrontHeight;
    var left = Math.max(0, 0 - pan / scale);
    var right = Math.min(width, (width - pan) / scale);
    var top = scroll / scale;
    var bottom = Math.min(height * 7, top + height / scale);
    var frame = rail.item62;
    if (!frame) {
        frame = rail.createEmptyMovieClip("item62", 215);
        frame._dragRasterKey = 0 - 4; // EN/RU: Fixed camera outline / неподвижная рамка камеры.
        frame._hitWidth = 6;
        frame._hitHeight = 8;
        desktopChromeClip = frame;
        chromeWidth = 6;
        chromeHeight = 8;
        var painted = _root.paintChromeAtlasFrame();
        desktopChromeClip = false;
    }
    frame._visible = right > left && bottom > top;
    if (frame._visible) {
        frame._x = map._x + 2 + Math.floor(left * (map._hitWidth - 4) / width);
        frame._y = map._y + 2 + Math.floor(top * (map._hitHeight - 4) / (height * 7));
        frame._xscale = 100 * Math.max(1, Math.floor((right - left) * (map._hitWidth - 4) / width)) / frame._hitWidth;
        frame._yscale = 100 * Math.max(1, Math.floor((bottom - top) * (map._hitHeight - 4) / (height * 7))) / frame._hitHeight;
    }
}
