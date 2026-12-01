// Copyright (c) 2026 bhgv
// EN: Present the shelf and popups from copied ActionScript layout.
// RU: Показывать полку и меню по скопированной раскладке ActionScript.

function showDesktopPopup(drawer, open, body) {
    var anchor = body[0];
    var width = body[1];
    var height = body[2];
    var columns = 3 + !(!Math.max(0, 340 - height));
    var count = desktopMenuRows[open].length;
    var legend = !(open - 1) * !Math.max(0, 300 - height) * 72;
    var bodyWidth = Math.min(count, columns) * 49 + 11;
    var bodyHeight = Math.ceil(count / columns) * 32 + 11 + legend;
    body = [width - 66 - bodyWidth,
        Math.max(48, Math.min(anchor - 8, height - 8 - bodyHeight)),
        bodyWidth, bodyHeight, anchor, columns, legend];
    var plate = _root.drawDesktopChromeItem(drawer, 1, 55, [body[0], body[1], body[2], body[3]], 2, "", false);
    var pointer = _root.drawDesktopChromeItem(drawer, 2, 71, [body[0] + body[2] - 1,
        body[4] + 5, 12, 16], 3, "", false);
    var rows = desktopMenuRows[open];
    var row = 0;
    while (Math.max(0, rows.length - row)) {
        var line = Math.floor(row / body[5]);
        var column = row - line * body[5];
        var button = _root.drawDesktopChromeItem(drawer, 3 + row, 72 + row,
            [body[0] + 8 + 49 * column, body[1] + 8 + 32 * line, 44, 27], 1, rows[row], false);
        row = row + 1;
    }
    if (body[6] * !(!desktopRecentLabels)) {
        var labels = _root.drawDesktopChromeItem(drawer, 19, 88, [body[0] + 8,
            body[1] + body[3] - body[6], body[2] - 16, body[6] - 4], 0, desktopRecentLabels, false);
    }
}
