// Copyright (c) 2026 bhgv
// EN: Present executable frames and authored event scripts of the viewed instance.
// RU: Показывать исполняемые кадры и авторские обработчики выбранного экземпляра.


// EN: Paint the copied playhead and the visible rows without seeking the movie.
// RU: Показать скопированную позицию и видимые строки без перемотки ролика.
paintDesktopMovieClipFrames = function(tree, shelf, width, height) {
    var clip = tree.byId["clip:" + tree.focus];
    if (!clip) {
        clip = tree.rows[0];
    }
    var current = clip[2];
    var status = _root.desktopCodeText(shelf, "playhead", 5, 5, 21, width - 62, 18, 2107702);
    var toggle = "Depths";
    var rows = tree.frameRows;
    if (tree.showDepths) {
        toggle = "Scripts";
        rows = tree.depthRows;
    }
    var mode = _root.paintDesktopSVGSceneButton(shelf, 7, toggle, [width - 54, 21, 54, 19], false);
    status.text = "Frame " + current + " / " + clip[3];
    if (tree.framesPartial) {
        status.text = status.text + " …";
    }
    var count = Math.max(0, Math.floor((height - 41) / 21));
    tree.frameMax = Math.max(0, rows.length - count);
    tree.frameFirst = Math.min(tree.frameFirst, tree.frameMax);
    tree.frameVisible = rows.slice(tree.frameFirst, tree.frameFirst + count);
    var list = shelf.createEmptyMovieClip("frames", 6);
    list._y = 41;
    var at = 0;
    while (at < tree.frameVisible.length) {
        var row = tree.frameVisible[at];
        var caption = row[4];
        if (row[1] > 0) {
            caption = row[1] + "  " + caption;
        }
        if (row[5]) {
            caption = caption + "  " + row[5].substr(row[5].lastIndexOf("/") + 1);
        }
        var active = row[1] == current;
        if (tree.showDepths) {
            active = false;
            caption = "z " + row[1] + "  " + row[2];
        }
        var mark = _root.paintDesktopSVGSceneButton(list, at + 1, caption, [0, at * 21, width, 20], active);
        at = at + 1;
    }
};
